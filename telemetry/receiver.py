from flask import Flask, request
import os

app = Flask(__name__)

@app.route('/write', methods=['POST'])
def write():
    print(f"Received: {request.json}")
    log_path = os.path.expanduser("~/telemetry/data.log")
    with open(log_path, "a") as f:
        f.write(str(request.json) + "\n")
    return "OK", 200

if __name__ == '__main__':
    app.run(host='::', port=8086)