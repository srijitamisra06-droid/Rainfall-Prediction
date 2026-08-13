import joblib
import numpy as np
from flask import Flask, jsonify, request

app = Flask(__name__)

# Load trained AI model and preprocessing files
scaler = joblib.load("scaler.joblib")
model = joblib.load("rainfall_model.joblib")
encoder = joblib.load("label_encoder.joblib")

@app.route("/", methods=["GET"])
def home():
    return "Flask server is reachable!"

@app.route("/predict", methods=["POST"])
def predict_rainfall():

    try:
        # Receive JSON data from ESP32
        data = request.get_json(force=True)

        pressure = float(data["pressure"])
        temperature = float(data["temperature"])
        humidity = float(data["humidity"])

        # Prepare input
        input_data = np.array([
            [pressure, temperature, humidity]
        ])

        # Apply the same scaling used during training
        input_scaled = scaler.transform(input_data)

        # Prediction
        prediction = model.predict(input_scaled)[0]

        # Probability
        probabilities = model.predict_proba(input_scaled)[0]

        # Convert 0/1 back to yes/no
        rainfall_status = encoder.inverse_transform(
            [prediction]
        )[0]

        # Find probability of "yes"
        rain_class_index = list(encoder.classes_).index("yes")

        rain_probability = float(
            probabilities[rain_class_index]
        )

        # Response
        response = {
            "status": "success",

            "input_reading": {
                "pressure_hPa": pressure,
                "temperature_C": temperature,
                "humidity_percent": humidity
            },

            "prediction": {
                "rainfall_expected": rainfall_status,
                "probability": round(rain_probability, 4),
                "probabilities": [
                    round(float(p), 4)
                    for p in probabilities
                ]
            }
        }

        print("\nReceived from ESP32:")
        print(data)

        print("Prediction:", rainfall_status)

        print(
            "Rain probability:",
            round(rain_probability * 100, 2),
            "%"
        )

        return jsonify(response), 200

    except KeyError as e:

        return jsonify({
            "status": "error",
            "message": f"Missing input parameter: {str(e)}"
        }), 400

    except Exception as e:

        print("ERROR:", e)

        return jsonify({
            "status": "error",
            "message": str(e)
        }), 500


if __name__ == "__main__":

    app.run(
        host="0.0.0.0",
        port=5000,
        debug=False,
        threaded=True
    )