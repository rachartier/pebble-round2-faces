var Clay = require('@rebble/clay');
var clayConfig = require('./config');
var phone = require('./common/phone');

// Clay opens the settings page and sends the choices to the watch by itself.
phone.start(new Clay(clayConfig));
