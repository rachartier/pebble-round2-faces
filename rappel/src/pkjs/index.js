var Clay = require('@rebble/clay');
var clayConfig = require('./config');
var phone = require('./common/phone');

// Clay opens the settings page and sends the chosen colour to the watch by itself.
new Clay(clayConfig);
phone.start();
