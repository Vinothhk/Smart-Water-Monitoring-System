# from flask import Flask, request, jsonify, render_template
# from flask_cors import CORS
# from datetime import datetime, timedelta
# import threading

# app = Flask(__name__)
# CORS(app)

# # In-memory data storage
# latest_data = {
#     "flowRate": 0.0,
#     "totalLitres": 0.0,
#     "valveStatus": True,
#     "timestamp": datetime.now()
# }
# valve_command = "NONE"

# # Weekly usage simulation (reset daily)
# daily_usage = {
#     "Mon": 0, "Tue": 0, "Wed": 0, "Thu": 0,
#     "Fri": 0, "Sat": 0, "Sun": 0
# }

# @app.route('/')
# def index():
#     return render_template('index.html')

# @app.route('/update_flow', methods=['POST'])
# def update_flow():
#     global latest_data
#     data = request.get_json()
#     if data:
#         latest_data["flowRate"] = float(data.get("flowRate", 0))
#         latest_data["totalLitres"] = float(data.get("totalLitres", 0))
#         latest_data["valveStatus"] = data.get("valveStatus", True)
#         latest_data["timestamp"] = datetime.now()

#         # Update daily usage
#         day = datetime.now().strftime("%a")
#         daily_usage[day] = round(latest_data["totalLitres"], 1)

#         return jsonify({"status": "ok"}), 200
#     return jsonify({"error": "Invalid data"}), 400

# @app.route('/api/data')
# def get_data():
#     return jsonify({
#         "flowRate": latest_data["flowRate"],
#         "totalLitres": latest_data["totalLitres"],
#         "valveStatus": latest_data["valveStatus"],
#         "dailyUsage": [{"day": k, "usage": v} for k, v in daily_usage.items()]
#     })

# @app.route('/toggle_valve', methods=['POST'])
# def toggle_valve():
#     global valve_command
#     command = request.get_json().get("command", "")
#     if command in ["OPEN", "CLOSE"]:
#         valve_command = command
#         return jsonify({"status": "sent"})
#     return jsonify({"error": "invalid"}), 400

# @app.route('/get_valve_command')
# def get_valve_command():
#     global valve_command
#     command_to_send = valve_command
#     valve_command = "NONE"
#     return command_to_send

# if __name__ == '__main__':
#     app.run(host='0.0.0.0', port=5000, debug=True)


from flask import Flask, request, jsonify, render_template
from flask_cors import CORS
from datetime import datetime, timedelta
import threading

app = Flask(__name__)
CORS(app)

# In-memory data storage
latest_data = {
    "flowRate": 0.0,
    "totalLitres": 0.0,
    "valveStatus": False,  # Changed to False (closed by default)
    "timestamp": datetime.now()
}
valve_command = "NONE"

# Weekly usage simulation (reset daily)
daily_usage = {
    "Mon": 0, "Tue": 0, "Wed": 0, "Thu": 0,
    "Fri": 0, "Sat": 0, "Sun": 0
}

@app.route('/')
def index():
    return render_template('index.html')

@app.route('/update_flow', methods=['POST'])
def update_flow():
    global latest_data
    data = request.get_json()
    
    # Debug logging
    print(f"Received data: {data}")
    
    if data:
        latest_data["flowRate"] = float(data.get("flowRate", 0))
        latest_data["totalLitres"] = float(data.get("totalLitres", 0))
        latest_data["valveStatus"] = bool(data.get("valveStatus", False))
        latest_data["timestamp"] = datetime.now()

        # Update daily usage
        day = datetime.now().strftime("%a")
        daily_usage[day] = round(latest_data["totalLitres"], 1)

        print(f"Updated data: Flow={latest_data['flowRate']}, Total={latest_data['totalLitres']}, Valve={latest_data['valveStatus']}")
        
        return jsonify({"status": "ok"}), 200
    
    return jsonify({"error": "Invalid data"}), 400

@app.route('/api/data')
def get_data():
    # Return current data for frontend
    response = {
        "flowRate": round(latest_data["flowRate"], 2),
        "totalLitres": round(latest_data["totalLitres"], 2),
        "valveStatus": latest_data["valveStatus"],
        "dailyUsage": [{"day": k, "usage": v} for k, v in daily_usage.items()],
        "lastUpdate": latest_data["timestamp"].strftime("%Y-%m-%d %H:%M:%S")
    }
    print(f"Sending to frontend: {response}")
    return jsonify(response)

@app.route('/toggle_valve', methods=['POST'])
def toggle_valve():
    global valve_command
    data = request.get_json()
    command = data.get("command", "")
    
    print(f"Received valve command: {command}")
    
    if command in ["OPEN", "CLOSE"]:
        valve_command = command
        print(f"Valve command set to: {valve_command}")
        return jsonify({"status": "sent", "command": command})
    
    return jsonify({"error": "invalid command"}), 400

@app.route('/get_valve_command')
def get_valve_command():
    global valve_command
    command_to_send = valve_command
    valve_command = "NONE"  # Reset after sending
    print(f"Arduino requesting command, sending: {command_to_send}")
    return command_to_send

@app.route('/reset_total', methods=['POST'])
def reset_total():
    """Optional: Reset total litres counter"""
    global latest_data
    latest_data["totalLitres"] = 0.0
    
    # Reset daily usage
    day = datetime.now().strftime("%a")
    daily_usage[day] = 0.0
    
    return jsonify({"status": "reset"})

if __name__ == '__main__':
    print("="*50)
    print("WaterFlow Dashboard Starting...")
    print("Access at: http://192.168.138.28:5000")
    print("="*50)
    app.run(host='0.0.0.0', port=5000, debug=True)