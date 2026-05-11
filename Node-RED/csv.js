let data = flow.get("mulla_ajalugu") || [];

let header = "Kuupäev,Kellaaeg,Temperatuur C,Niiskus %,pH tase,Elektrijuhtivus mS/cm\n";

let rows = data.map(row =>
    row.kuupaev + "," +
    row.kellaaeg + "," +
    row.temperatuur + "," +
    row.niiskus + "," +
    row.ph + "," +
    row.ec
).join("\n");

msg.payload = header + rows + "\n";

let now = new Date();

let filename =
    "Mullaandmed_" +
    now.getFullYear() + "-" +
    String(now.getMonth() + 1).padStart(2, "0") + "-" +
    String(now.getDate()).padStart(2, "0") + "_" +
    String(now.getHours()).padStart(2, "0") + "-" +
    String(now.getMinutes()).padStart(2, "0") + "-" +
    String(now.getSeconds()).padStart(2, "0") +
    ".csv";

msg.filename =
    "C:\\Users\\liisr\\OneDrive - Tallinna Tehnikaülikool\\Riistvara arendus ja programmeerimine. Magister\\Lõputöö\\CSV\\" +
    filename;

msg.saveInfo = {
    aeg: now.toLocaleTimeString("et-EE"),
    read: data.length,
    fail: filename
};

return msg;