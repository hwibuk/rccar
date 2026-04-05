import eventlet
eventlet.monkey_patch()
from flask import Flask, render_template
from flask_socketio import SocketIO, emit

app = Flask(__name__)
socketio = SocketIO(app, cors_allowed_origins="*", async_mode='eventlet')

@app.route('/')
def index():
    return render_template('index.html')

@socketio.on('encoder_update')
def handle_encoder(data):
    try:
        # ESP32가 보낸 상세 데이터를 추출 (값이 없으면 0.0 기본값)
        socketio.emit('graph_update', {
            'left': int(data.get('left', 0)),
            'right': int(data.get('right', 0)),
            'spdL': float(data.get('spdL', 0.0)),
            'spdR': float(data.get('spdR', 0.0)),
            'dist': float(data.get('dist', 0.0)),
            'pTerm': float(data.get('pTerm', 0.0)),
            'iTerm': float(data.get('iTerm', 0.0)),
            'dTerm': float(data.get('dTerm', 0.0)),
            'lpwm': int(data.get('lpwm', 0))
        }, include_self=False)
    except Exception as e:
        print(f"Data Error: {e}")

@socketio.on('update_pid')
def handle_pid(data):
    socketio.emit('pid_command', data)

@socketio.on('control')
def handle_control(data):
    socketio.emit('control', data)

@socketio.on('reset_encoder')
def handle_reset():
    socketio.emit('reset_encoder')

@socketio.on('pid_ack')
def handle_pid_ack(data):
    socketio.emit('pid_confirm', data)

if __name__ == '__main__':
    socketio.run(app, host='0.0.0.0', port=8000)