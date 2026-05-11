let data = flow.get("mulla_ajalugu") || [];
let d = msg.payload;
let now = Date.now();
let dt = new Date(now);

data.push({
    time: now,
    kuupaev: dt.toLocaleDateString("et-EE"),
    kellaaeg: dt.toLocaleTimeString("et-EE"),
    temperatuur: d.temperature,
    niiskus: d.moisture_percent,
    ph: d.ph,
    ec: d.ec_ms_cm
});

let oneHourAgo = now - 60 * 60 * 1000;
data = data.filter(row => row.time >= oneHourAgo);

flow.set("mulla_ajalugu", data);

msg.payload = "Mälus ridu: " + data.length;
return msg;