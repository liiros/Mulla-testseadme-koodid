flow.set("mullaloimis", msg.payload);

msg.payload = "Valitud mullalõimis: " + msg.payload;
return msg;