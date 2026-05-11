let info = msg.saveInfo || {};

msg.payload =
    "✅ Salvestatud<br>" +
    "<b>Aeg:</b> " + info.aeg + "<br>" +
    "<b>Ridu:</b> " + info.read + "<br>" +
    "<b>Fail:</b> " + info.fail;

return msg;