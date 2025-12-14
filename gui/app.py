#!/usr/bin/env python3
"""
Flask Web GUI for OS Process Synchronization Demonstrator
Real-time visualization of Producer-Consumer, Reader-Writer, and Dining Philosophers
"""

from flask import Flask, render_template, jsonify, request
from flask_socketio import SocketIO, emit
import subprocess
import threading
import time
import json
import os
import re
from datetime import datetime

app = Flask(__name__)
app.config['SECRET_KEY'] = 'synchronization-demo-secret'
socketio = SocketIO(app, cors_allowed_origins="*")

# Simulation state
simulation_state = {
    'running': False,
    'process': None,
    'stats': {
        'producer_consumer': {
            'buffer': [0] * 5,
            'buffer_count': 0,
            'produced': 0,
            'consumed': 0,
            'page_faults': 0
        },
        'reader_writer': {
            'data': 0,
            'active_readers': 0,
            'total_reads': 0,
            'total_writes': 0,
            'reader_states': {},
            'writer_states': {}
        },
        'dining_philosophers': {
            'philosophers': [
                {'id': i, 'state': 'THINKING', 'meals': 0}
                for i in range(5)
            ],
            'forks': [True] * 5  # True = available
        },
        'scheduler': {
            'processes': [],
            'current_process': None
        },
        'supervisor': {
            'deadlocks': 0,
            'starvations': 0,
            'recoveries': 0
        }
    },
    'logs': []
}

def parse_log_line(line):
    """Parse simulation log output and extract structured data."""
    global simulation_state
    
    # Remove ANSI color codes
    line = re.sub(r'\x1b\[[0-9;]+m', '', line)
    
    # Add to logs
    simulation_state['logs'].append({
        'time': datetime.now().strftime('%H:%M:%S.%f')[:-3],
        'message': line.strip()
    })
    
    # Keep only last 100 logs
    if len(simulation_state['logs']) > 100:
        simulation_state['logs'] = simulation_state['logs'][-100:]
    
    # Producer-Consumer parsing
    if 'Producer-' in line and 'produced item' in line:
        match = re.search(r'produced item (\d+).*Buffer count: (\d+)', line)
        if match:
            simulation_state['stats']['producer_consumer']['produced'] += 1
            simulation_state['stats']['producer_consumer']['buffer_count'] = int(match.group(2))
    
    elif 'Consumer-' in line and 'consumed item' in line:
        match = re.search(r'consumed item (\d+).*Buffer count: (\d+)', line)
        if match:
            simulation_state['stats']['producer_consumer']['consumed'] += 1
            simulation_state['stats']['producer_consumer']['buffer_count'] = int(match.group(2))
    
    elif 'Page fault' in line:
        match = re.search(r'Total page faults: (\d+)', line)
        if match:
            simulation_state['stats']['producer_consumer']['page_faults'] = int(match.group(1))
    
    # Reader-Writer parsing
    elif 'Reader-' in line and 'reading data' in line:
        match = re.search(r'Reader-(\d+).*reading data: (\d+).*Active readers: (\d+)', line)
        if match:
            reader_id = int(match.group(1))
            data_value = int(match.group(2))
            active_readers = int(match.group(3))
            simulation_state['stats']['reader_writer']['data'] = data_value
            simulation_state['stats']['reader_writer']['active_readers'] = active_readers
            simulation_state['stats']['reader_writer']['total_reads'] += 1
            simulation_state['stats']['reader_writer']['reader_states'][reader_id] = 'reading'
    
    elif 'Writer-' in line and 'writing data' in line:
        match = re.search(r'Writer-(\d+).*writing data: (\d+)', line)
        if match:
            writer_id = int(match.group(1))
            data_value = int(match.group(2))
            simulation_state['stats']['reader_writer']['data'] = data_value
            simulation_state['stats']['reader_writer']['total_writes'] += 1
            simulation_state['stats']['reader_writer']['writer_states'][writer_id] = 'writing'
    
    # Dining Philosophers parsing
    elif 'Philosopher-' in line:
        match = re.search(r'Philosopher-(\d+) is (thinking|hungry|eating)', line)
        if match:
            phil_id = int(match.group(1))
            state = match.group(2).upper()
            simulation_state['stats']['dining_philosophers']['philosophers'][phil_id]['state'] = state
            
            if 'meal #' in line:
                meal_match = re.search(r'meal #(\d+)', line)
                if meal_match:
                    simulation_state['stats']['dining_philosophers']['philosophers'][phil_id]['meals'] = int(meal_match.group(1))
    
    # Scheduler parsing
    elif 'Scheduler: Running' in line:
        # Match: "Scheduler: Running Producer-Consumer-System (Producer-Consumer) | CPU time: 50ms"
        match = re.search(r'Running ([^\(]+?) \(([^\)]+)\)', line)
        if match:
            simulation_state['stats']['scheduler']['current_process'] = {
                'name': match.group(1).strip(),
                'type': match.group(2).strip()
            }
    
    # Supervisor/Deadlock/Starvation
    elif 'DEADLOCK DETECTED' in line:
        simulation_state['stats']['supervisor']['deadlocks'] += 1
    
    elif 'STARVATION DETECTED' in line:
        simulation_state['stats']['supervisor']['starvations'] += 1
    
    elif 'Recovery count incremented' in line or 'Recovery #' in line:
        match = re.search(r'Recovery (?:count incremented to |#)(\d+)', line)
        if match:
            simulation_state['stats']['supervisor']['recoveries'] = int(match.group(1))

def run_simulation_process(duration=30, mode=1, delay_ms=100):
    """Run the C++ simulation and parse output in real-time.
    
    Args:
        duration: Duration in seconds
        mode: 1=All, 2=Producer-Consumer, 3=Reader-Writer, 4=Dining Philosophers
        delay_ms: Delay in milliseconds between updates for better visualization
    """
    global simulation_state
    
    try:
        # Path to the compiled executable
        exe_path = os.path.join(
            os.path.dirname(os.path.dirname(__file__)),
            'build', 'os_sync_simulator'
        )
        
        if not os.path.exists(exe_path):
            print(f"ERROR: Executable not found at {exe_path}")
            socketio.emit('error', {'message': 'Simulation executable not found. Please run "make" first.'})
            return
        
        # Start the simulation process
        process = subprocess.Popen(
            [exe_path],
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            bufsize=1,
            universal_newlines=True,
            cwd=os.path.dirname(os.path.dirname(__file__))
        )
        
        simulation_state['process'] = process
        
        # Send menu choice based on mode
        process.stdin.write(f'{mode}\n')
        process.stdin.flush()
        
        # Read output line by line with timeout
        start_time = time.time()
        for line in iter(process.stdout.readline, ''):
            # Check if we should stop
            if not simulation_state['running']:
                break
            
            # Check if duration has elapsed
            elapsed_time = time.time() - start_time
            if elapsed_time >= duration:
                print(f"Duration {duration}s reached, stopping simulation...")
                break
            
            parse_log_line(line)
            
            # Emit updates to all connected clients
            socketio.emit('update', simulation_state['stats'])
            
            # Configurable delay for better visualization
            time.sleep(delay_ms / 1000.0)
        
        # Ensure process is terminated
        try:
            if process.poll() is None:  # Process still running
                print("Terminating process...")
                process.terminate()
                process.wait(timeout=5)
        except subprocess.TimeoutExpired:
            print("Process didn't terminate gracefully, killing...")
            process.kill()
            process.wait()
        
    except Exception as e:
        print(f"Error running simulation: {e}")
        socketio.emit('error', {'message': str(e)})
    
    finally:
        # Clean up process
        if simulation_state['process'] and simulation_state['process'].poll() is None:
            try:
                simulation_state['process'].kill()
                simulation_state['process'].wait()
            except:
                pass
        
        simulation_state['running'] = False
        simulation_state['process'] = None
        socketio.emit('simulation_stopped')

@app.route('/')
def index():
    """Serve the main dashboard."""
    return render_template('index.html')

@app.route('/api/status')
def get_status():
    """Get current simulation status."""
    return jsonify({
        'running': simulation_state['running'],
        'stats': simulation_state['stats']
    })

@app.route('/api/logs')
def get_logs():
    """Get recent logs."""
    return jsonify({
        'logs': simulation_state['logs'][-50:]  # Last 50 logs
    })

@socketio.on('start_simulation')
def handle_start_simulation(data):
    """Start the simulation."""
    global simulation_state
    
    if simulation_state['running']:
        emit('error', {'message': 'Simulation already running'})
        return
    
    duration = data.get('duration', 30)
    mode = data.get('mode', 1)  # 1=All, 2=PC, 3=RW, 4=DP
    delay_ms = data.get('delay', 100)  # Default 100ms delay
    
    print(f"Starting simulation: mode={mode}, duration={duration}s, delay={delay_ms}ms")
    
    # Reset state
    simulation_state['running'] = True
    simulation_state['stats'] = {
        'producer_consumer': {
            'buffer': [0] * 5,
            'buffer_count': 0,
            'produced': 0,
            'consumed': 0,
            'page_faults': 0
        },
        'reader_writer': {
            'data': 0,
            'active_readers': 0,
            'total_reads': 0,
            'total_writes': 0,
            'reader_states': {},
            'writer_states': {}
        },
        'dining_philosophers': {
            'philosophers': [
                {'id': i, 'state': 'THINKING', 'meals': 0}
                for i in range(5)
            ],
            'forks': [True] * 5
        },
        'scheduler': {
            'processes': [],
            'current_process': None
        },
        'supervisor': {
            'deadlocks': 0,
            'starvations': 0,
            'recoveries': 0
        }
    }
    simulation_state['logs'] = []
    
    # Start simulation in background thread
    thread = threading.Thread(target=run_simulation_process, args=(duration, mode, delay_ms))
    thread.daemon = True
    thread.start()
    
    emit('simulation_started', {'mode': mode, 'duration': duration, 'delay': delay_ms})

@socketio.on('stop_simulation')
def handle_stop_simulation():
    """Stop the simulation."""
    global simulation_state
    
    if simulation_state['running']:
        simulation_state['running'] = False
        if simulation_state['process']:
            try:
                simulation_state['process'].terminate()
                simulation_state['process'].wait(timeout=5)
            except:
                simulation_state['process'].kill()
        
        emit('simulation_stopped', broadcast=True)

@socketio.on('connect')
def handle_connect():
    """Handle client connection."""
    emit('status', {
        'running': simulation_state['running'],
        'stats': simulation_state['stats']
    })

if __name__ == '__main__':
    print("\n" + "="*60)
    print("  OS Process Synchronization Demonstrator - Web GUI")
    print("="*60)
    print("\n  Starting server on http://localhost:8080")
    print("  Open this URL in your web browser to view the dashboard\n")
    print("  Press Ctrl+C to stop the server")
    print("="*60 + "\n")
    
    socketio.run(app, host='0.0.0.0', port=8080, debug=False, allow_unsafe_werkzeug=True)
