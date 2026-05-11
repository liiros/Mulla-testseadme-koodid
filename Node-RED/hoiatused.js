let d = msg.payload;

let temp = d.temperature;
let niiskus = d.moisture_percent;
let ph = d.ph;
let ec = d.ec_ms_cm;

let soovitused = [];
let probleemid = 0;

// Kontrolli, kas andmed on olemas
if (
    temp === undefined ||
    niiskus === undefined ||
    ph === undefined ||
    ec === undefined
) {
    msg.payload = "⚠️ Kontrolli andureid kõik väärtused ei jõua süsteemi.";
    return msg;
}

// NIISKUS
if (niiskus < 20) {
    soovitused.push("💧 Niiskus on madal muld vajab kastmist, et toitainete omastamine oleks parem.");
    probleemid++;
}

if (niiskus > 80) {
    soovitused.push("🌊 Muld on liiga märg liiga märjas mullas on hapnikku vähe ja juured võivad hakata mädanema. Ära praegu kasta.");
    probleemid++;
}

// TEMPERATUUR
if (temp < 15) {
    soovitused.push("❄️ Temperatuur on madal toitainete omastamine juurte kaudu on häiritud ja kasv võib seiskuda.");
    probleemid++;
}

if (temp > 28) {
    soovitused.push("🔥 Temperatuur on kõrge kasv võib seiskuda, taimed võivad minna stressi ja toitainete omastamine on häiritud. Kaalu lehe kaudu väetamise võimalust.");
    probleemid++;
}

// pH
if (ph < 5.5) {
    soovitused.push("🟠 pH on madal muld on happeline. pH tõstmiseks võib kasutada lubiväetisi.");
    probleemid++;
}

if (ph > 7.5) {
    soovitused.push("🟠 pH on kõrge vali kasvukohale taimed, mis taluvad kõrgemat pH-d. Suures mahus on mulda happelisemaks muuta keeruline.");
    probleemid++;
}

// EC
if (ec > 2.5) {
    soovitused.push("⚡ Elektrijuhtivus on kõrge kontrolli toitainete sisaldust ja hinda, kas tegemist võib olla üleväetamise või ohtliku sooldumisega.");
    probleemid++;
}

if (ec < 0.2) {
    soovitused.push("🌱 Elektrijuhtivus on madal muld võib vajada väetamist. Saada mullaproov laborisse, et kontrollida põhiliste toitainete sisaldust mullas.");
    probleemid++;
}

// ÜLDINE SOOVITUS
if (probleemid > 1) {
    soovitused.push("🧪 Mitmed näitajad on normist väljas soovitatav on saata mullaproov laborisse täpsemaks analüüsiks.");
}

// ANDURIKONTROLLI SOOVITUS
if (niiskus === 0 || temp === 0 || ph === 0 || ec === 0) {
    soovitused.push("🔎 Kontrolli andureid mõni väärtus on 0 ja see võib viidata ühenduse, kalibreerimise või mõõtmise probleemile.");
}

// KUI KÕIK OK
if (soovitused.length === 0) {
    msg.payload = "✅ Kõik näitajad on normis.";
} else {
    msg.payload = soovitused.join("<br><br>");
}

msg.payload = "<span style='font-weight: normal;'>" + soovitused.join("<br><br>") + "</span>";

return msg;