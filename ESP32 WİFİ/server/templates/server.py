from flask import Flask, request, jsonify, send_from_directory
import json
from datetime import datetime

app = Flask(__name__)

LOG_FILE = "logs.json"

def save_log(data):
    try:
        with open(LOG_FILE, "r") as f:
            logs = json.load(f)
    except:
        logs = []

    data["time"] = datetime.now().strftime("%H:%M:%S")
    logs.append(data)

    with open(LOG_FILE, "w") as f:
        json.dump(logs, f, indent=2)

@app.route("/log", methods=["POST"])
def receive_log():
    data = request.json
    save_log(data)
    return {"status": "ok"}

@app.route("/logs")
def get_logs():
    try:
        with open(LOG_FILE, "r") as f:
            return jsonify(json.load(f))
    except:
        return jsonify([])

@app.route("/")
def index():
    return send_from_directory(".", "index.html")

@app.route("/style.css")
def style():
    return send_from_directory(".", "style.css")

if __name__ == "__main__":
    app.run(host="0.0.0.0", port=5000)