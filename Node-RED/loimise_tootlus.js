let d = msg.payload;

let loimis = flow.get("mullaloimis") || "Kerge liivsavi";

const config = {
    "Saviliiv": {
        temp: { min: 0, lowRed: 6, greenLow: 14, greenHigh: 24, highRed: 30, max: 40 },
        niiskus: { min: 0, lowRed: 8, greenLow: 14, greenHigh: 24, highRed: 32, max: 100 },
        ph: { min: 0, lowRed: 5.2, greenLow: 6.0, greenHigh: 6.8, highRed: 7.5, max: 14 },
        ec: { min: 0, lowRed: 0.2, greenLow: 0.6, greenHigh: 1.5, highRed: 2.5, max: 15 }
    },
    "Kerge liivsavi": {
        temp: { min: 0, lowRed: 5, greenLow: 15, greenHigh: 25, highRed: 30, max: 40 },
        niiskus: { min: 0, lowRed: 10, greenLow: 18, greenHigh: 30, highRed: 38, max: 100 },
        ph: { min: 0, lowRed: 5.4, greenLow: 6.2, greenHigh: 7.0, highRed: 7.6, max: 14 },
        ec: { min: 0, lowRed: 0.3, greenLow: 0.8, greenHigh: 1.8, highRed: 3.0, max: 15 }
    },
    "Keskmine liivsavi": {
        temp: { min: 0, lowRed: 5, greenLow: 15, greenHigh: 24, highRed: 29, max: 40 },
        niiskus: { min: 0, lowRed: 14, greenLow: 22, greenHigh: 36, highRed: 45, max: 100 },
        ph: { min: 0, lowRed: 5.6, greenLow: 6.4, greenHigh: 7.2, highRed: 7.8, max: 14 },
        ec: { min: 0, lowRed: 0.4, greenLow: 1.0, greenHigh: 2.2, highRed: 3.5, max: 15 }
    },
    "Savi": {
        temp: { min: 0, lowRed: 6, greenLow: 16, greenHigh: 24, highRed: 28, max: 40 },
        niiskus: { min: 0, lowRed: 18, greenLow: 28, greenHigh: 45, highRed: 55, max: 100 },
        ph: { min: 0, lowRed: 5.8, greenLow: 6.5, greenHigh: 7.4, highRed: 8.0, max: 14 },
        ec: { min: 0, lowRed: 0.5, greenLow: 1.2, greenHigh: 2.5, highRed: 4.0, max: 15 }
    }
};

let c = config[loimis] || config["Kerge liivsavi"];

let temp = Number(d.temperature);
let niiskus = Number(d.moisture_percent);
let ph = Number(d.ph);
let ec = Number(d.ec_ms_cm);

function gaugeMsg(value, piirid) {
    return {
        payload: value,
        ui_update: {
            min: piirid.min,
            max: piirid.max,
            segments: [
                { from: piirid.min, color: "#ef5350" },
                { from: piirid.lowRed, color: "#ffc107" },
                { from: piirid.greenLow, color: "#4caf50" },
                { from: piirid.greenHigh, color: "#ffc107" },
                { from: piirid.highRed, color: "#ef5350" }
            ]
        }
    };
}

return [
    gaugeMsg(temp, c.temp),
    gaugeMsg(niiskus, c.niiskus),
    gaugeMsg(ph, c.ph),
    gaugeMsg(ec, c.ec)
];