.pragma library

var units = ["B", "KB", "MB", "GB", "TB", "PB"];

function scaled(value) {
    if (!isFinite(value) || value <= 0) {
        return { value: 0, unit: "B" };
    }
    var exponent = Math.min(Math.floor(Math.log(value) / Math.log(1024)), units.length - 1);
    return {
        value: value / Math.pow(1024, exponent),
        unit: units[exponent]
    };
}

function bytes(value) {
    var s = scaled(value);
    var decimals = s.value < 10 && s.value > 0 && s.unit !== "B" ? 1 : 0;
    return s.value.toFixed(decimals) + " " + s.unit;
}

function shortBytes(value) {
    var s = scaled(value);
    if (s.value === 0) {
        return "0";
    }
    var decimals = s.value < 10 && s.unit !== "B" ? 1 : 0;
    return s.value.toFixed(decimals) + s.unit.substring(0, 1);
}

function speed(value) {
    if (!isFinite(value) || value < 1) {
        return "0 B/s";
    }
    return bytes(value) + "/s";
}

function shortSpeed(value) {
    var s = scaled(value);
    if (s.value === 0) {
        return "0";
    }
    var decimals = s.value < 10 && s.unit !== "B" ? 1 : 0;
    return s.value.toFixed(decimals) + s.unit.substring(0, 1);
}
