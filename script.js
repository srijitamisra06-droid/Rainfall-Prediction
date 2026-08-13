// =====================================================
// ESP32 IP ADDRESS
// =====================================================

const ESP32_URL = "http://10.134.180.176";


// =====================================================
// HISTORICAL DATA STORAGE
// =====================================================

// Load previously stored data from browser
let historicalData = JSON.parse(
    localStorage.getItem("rainfallData")
) || [];


// =====================================================
// 5 MINUTE STORAGE INTERVAL
// =====================================================

// Live data will be updated every 2 seconds,
// but historical data will be stored only once
// every 5 minutes.

const STORAGE_INTERVAL = 5 * 60 * 1000;


// Get the time when the last historical data
// was stored.

let lastStoredTime = Number(
    localStorage.getItem("lastStoredTime")
) || 0;


// =====================================================
// GET DATA FROM ESP32
// =====================================================

async function getSensorData() {

    try {

        // -------------------------------------------------
        // REQUEST DATA FROM ESP32
        // -------------------------------------------------

        const response = await fetch(
            ESP32_URL + "/api/data"
        );


        // Check response

        if (!response.ok) {

            throw new Error(
                "ESP32 response error"
            );

        }


        // Convert response to JSON

        const data = await response.json();


        console.log(
            "ESP32 Data:",
            data
        );


        // =================================================
        // SENSOR DATA
        // =================================================

        const temperature =
            Number(data.temperature);

        const humidity =
            Number(data.humidity);

        const pressure =
            Number(data.pressure_hPa);

        const smoke =
            Number(data.smoke_ppm);


        // =================================================
        // DISPLAY TEMPERATURE
        // =================================================

        document.getElementById(
            "temperature"
        ).textContent =
            temperature.toFixed(1);


        // =================================================
        // DISPLAY HUMIDITY
        // =================================================

        document.getElementById(
            "humidity"
        ).textContent =
            humidity.toFixed(1);


        // =================================================
        // DISPLAY PRESSURE
        // =================================================

        document.getElementById(
            "pressure"
        ).textContent =
            pressure.toFixed(2);


        // =================================================
        // DISPLAY SMOKE
        // =================================================

        document.getElementById(
            "smoke"
        ).textContent =
            smoke.toFixed(1);


        // =================================================
        // RAINFALL PREDICTION
        // =================================================

        const prediction =
            data.rainfall_prediction;


        const probability =
            Number(
                data.rainfall_probability
            );


        // Get HTML elements

        const predictionElement =
            document.getElementById(
                "prediction"
            );


        const probabilityElement =
            document.getElementById(
                "probability"
            );


        const progressElement =
            document.getElementById(
                "progress"
            );


        // =================================================
        // DISPLAY RAINFALL PREDICTION
        // =================================================

        if (prediction === "yes") {

            predictionElement.innerHTML =
                "🌧️ RAINFALL EXPECTED";

            predictionElement.style.color =
                "#38bdf8";

        }

        else if (prediction === "no") {

            predictionElement.innerHTML =
                "☀️ NO RAINFALL EXPECTED";

            predictionElement.style.color =
                "#86efac";

        }

        else {

            predictionElement.innerHTML =
                prediction;

            predictionElement.style.color =
                "white";

        }


        // =================================================
        // DISPLAY PROBABILITY
        // =================================================

        probabilityElement.textContent =
            probability.toFixed(1);


        // Progress bar

        progressElement.style.width =
            probability + "%";


        // =================================================
        // CONNECTION STATUS
        // =================================================

        document.getElementById(
            "connectionStatus"
        ).textContent =
            "ESP32 Connected";


        document.getElementById(
            "statusDot"
        ).style.background =
            "#22c55e";


        // =================================================
        // LAST UPDATE
        // =================================================

        const now = new Date();


        document.getElementById(
            "lastUpdate"
        ).textContent =
            now.toLocaleTimeString();


        // =================================================
        // CHECK 5 MINUTE STORAGE INTERVAL
        // =================================================

        const currentTime =
            Date.now();


        if (
            currentTime - lastStoredTime >=
            STORAGE_INTERVAL
        ) {

            // Store the current sensor data

            storeSensorData(

                temperature,

                humidity,

                smoke,

                pressure,

                prediction

            );


            // Update last stored time

            lastStoredTime =
                currentTime;


            // Save last stored time

            localStorage.setItem(
                "lastStoredTime",
                lastStoredTime
            );


            console.log(
                "Historical data stored."
            );

        }

    }


    // =================================================
    // ESP32 CONNECTION ERROR
    // =================================================

    catch (error) {

        console.error(
            "ESP32 connection error:",
            error
        );


        document.getElementById(
            "connectionStatus"
        ).textContent =
            "ESP32 Disconnected";


        document.getElementById(
            "statusDot"
        ).style.background =
            "#ef4444";

    }

}


// =====================================================
// STORE SENSOR DATA
// =====================================================

function storeSensorData(

    temperature,

    humidity,

    smoke,

    pressure,

    rainfallPrediction

) {

    // Current date and time

    const now = new Date();


    // -------------------------------------------------
    // DATE
    // -------------------------------------------------

    const date =
        now.toLocaleDateString(
            "en-IN"
        );


    // -------------------------------------------------
    // TIME
    // -------------------------------------------------

    const time =
        now.toLocaleTimeString(
            "en-IN"
        );


    // -------------------------------------------------
    // CREATE DATA OBJECT
    // -------------------------------------------------

    const data = {

        date:
            date,

        time:
            time,

        temperature:
            Number(temperature),

        humidity:
            Number(humidity),

        smoke:
            Number(smoke),

        pressure:
            Number(pressure),

        rainfallPrediction:
            rainfallPrediction

    };


    // -------------------------------------------------
    // ADD DATA TO ARRAY
    // -------------------------------------------------

    historicalData.push(
        data
    );


    // -------------------------------------------------
    // SAVE TO BROWSER
    // -------------------------------------------------

    localStorage.setItem(

        "rainfallData",

        JSON.stringify(
            historicalData
        )

    );


    // -------------------------------------------------
    // UPDATE TABLE
    // -------------------------------------------------

    updateHistoryTable();

}


// =====================================================
// UPDATE PREVIOUS DATA TABLE
// =====================================================

function updateHistoryTable() {

    const tableBody =
        document.getElementById(
            "historyTableBody"
        );


    // If table doesn't exist, stop

    if (!tableBody) {

        return;

    }


    // Clear existing table

    tableBody.innerHTML = "";


    // =================================================
    // NEWEST DATA FIRST
    // =================================================

    const reversedData =
        [...historicalData].reverse();


    // =================================================
    // CREATE TABLE ROWS
    // =================================================

    reversedData.forEach(
        item => {

            const row =
                document.createElement(
                    "tr"
                );


            // -------------------------------------------------
            // RAINFALL PREDICTION DISPLAY
            // -------------------------------------------------

            let predictionText =
                item.rainfallPrediction;


            let predictionClass =
                "";


            if (
                item.rainfallPrediction ===
                "yes"
            ) {

                predictionText =
                    "🌧️ RAINFALL EXPECTED";

                predictionClass =
                    "rain-yes";

            }


            else if (
                item.rainfallPrediction ===
                "no"
            ) {

                predictionText =
                    "☀️ NO RAINFALL";

                predictionClass =
                    "rain-no";

            }


            // -------------------------------------------------
            // TABLE ROW
            // -------------------------------------------------

            row.innerHTML = `

                <td>
                    ${item.date}
                </td>

                <td>
                    ${item.time}
                </td>

                <td>
                    ${Number(
                        item.temperature
                    ).toFixed(2)} °C
                </td>

                <td>
                    ${Number(
                        item.humidity
                    ).toFixed(2)} %
                </td>

                <td>
                    ${Number(
                        item.pressure
                    ).toFixed(2)} hPa
                </td>

                <td>
                    ${Number(
                        item.smoke
                    ).toFixed(2)} ppm
                </td>

                <td class="${predictionClass}">
                    ${predictionText}
                </td>

            `;


            // Add row to table

            tableBody.appendChild(
                row
            );

        }
    );

}


// =====================================================
// DOWNLOAD CSV
// =====================================================

document
    .getElementById(
        "downloadCSV"
    )
    .addEventListener(
        "click",
        function () {


            // =================================================
            // CHECK DATA
            // =================================================

            if (
                historicalData.length === 0
            ) {

                alert(
                    "No historical data available."
                );

                return;

            }


            // =================================================
            // CSV HEADER
            // =================================================

            let csv =
                "Date,Time,Temperature (°C),Humidity (%),Smoke (ppm),Pressure (hPa),Rainfall Prediction\n";


            // =================================================
            // ADD DATA
            // =================================================

            historicalData.forEach(
                item => {

                    csv +=

                        `"${item.date}",` +

                        `"${item.time}",` +

                        `${Number(
                            item.temperature
                        ).toFixed(2)},` +

                        `${Number(
                            item.humidity
                        ).toFixed(2)},` +

                        `${Number(
                            item.smoke
                        ).toFixed(2)},` +

                        `${Number(
                            item.pressure
                        ).toFixed(2)},` +

                        `"${item.rainfallPrediction}"` +

                        `\n`;

                }
            );


            // =================================================
            // CREATE CSV FILE
            // =================================================

            const blob =
                new Blob(

                    [csv],

                    {
                        type:
                            "text/csv;charset=utf-8;"
                    }

                );


            // =================================================
            // CREATE DOWNLOAD URL
            // =================================================

            const url =
                URL.createObjectURL(
                    blob
                );


            // =================================================
            // CREATE DOWNLOAD LINK
            // =================================================

            const link =
                document.createElement(
                    "a"
                );


            link.href =
                url;


            link.download =
                "rainfall_sensor_history.csv";


            // Add link to page

            document.body.appendChild(
                link
            );


            // Start download

            link.click();


            // Remove link

            document.body.removeChild(
                link
            );


            // Release URL

            URL.revokeObjectURL(
                url
            );

        }
    );


// =====================================================
// CLEAR STORED DATA
// =====================================================

document
    .getElementById(
        "clearData"
    )
    .addEventListener(
        "click",
        function () {


            // =================================================
            // CONFIRMATION
            // =================================================

            const confirmDelete =
                confirm(

                    "Are you sure you want to delete all stored sensor data?"

                );


            if (
                confirmDelete
            ) {


                // -------------------------------------------------
                // CLEAR ARRAY
                // -------------------------------------------------

                historicalData = [];


                // -------------------------------------------------
                // REMOVE STORED DATA
                // -------------------------------------------------

                localStorage.removeItem(
                    "rainfallData"
                );


                // -------------------------------------------------
                // RESET STORAGE TIMER
                // -------------------------------------------------

                lastStoredTime =
                    0;


                localStorage.removeItem(
                    "lastStoredTime"
                );


                // -------------------------------------------------
                // UPDATE TABLE
                // -------------------------------------------------

                updateHistoryTable();


                // -------------------------------------------------
                // MESSAGE
                // -------------------------------------------------

                alert(
                    "All historical data has been deleted."
                );

            }

        }
    );


// =====================================================
// LOAD OLD DATA WHEN PAGE OPENS
// =====================================================

updateHistoryTable();


// =====================================================
// FIRST ESP32 REQUEST
// =====================================================

getSensorData();


// =====================================================
// UPDATE LIVE DATA EVERY 2 SECONDS
// =====================================================

setInterval(

    getSensorData,

    2000

);