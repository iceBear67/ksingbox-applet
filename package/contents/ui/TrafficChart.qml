import QtQuick
import org.kde.kirigami as Kirigami

import "format.js" as Format

Item {
    id: chart

    property var history: []
    property int windowSeconds: 60
    property color downloadColor: Kirigami.Theme.highlightColor
    property color uploadColor: "#e8a33d"
    property bool showGrid: true
    property bool minimal: false

    readonly property var points: {
        var list = history || [];
        var count = Math.min(list.length, windowSeconds);
        return count > 0 ? list.slice(list.length - count) : [];
    }

    readonly property real peakValue: {
        var maximum = 0;
        for (var i = 0; i < points.length; ++i) {
            var point = points[i];
            maximum = Math.max(maximum, point.down || 0, point.up || 0);
        }
        return maximum;
    }

    function rgba(color, alpha) {
        return "rgba(" + Math.round(color.r * 255) + ","
            + Math.round(color.g * 255) + ","
            + Math.round(color.b * 255) + ","
            + alpha + ")";
    }

    onHistoryChanged: canvas.requestPaint()
    onWindowSecondsChanged: canvas.requestPaint()
    onDownloadColorChanged: canvas.requestPaint()
    onUploadColorChanged: canvas.requestPaint()
    onMinimalChanged: canvas.requestPaint()
    onShowGridChanged: canvas.requestPaint()
    onWidthChanged: canvas.requestPaint()
    onHeightChanged: canvas.requestPaint()

    Canvas {
        id: canvas
        anchors.fill: parent

        onPaint: {
            var ctx = getContext("2d");
            var w = width;
            var h = height;
            ctx.clearRect(0, 0, w, h);
            if (w <= 0 || h <= 0) {
                return;
            }

            var padding = chart.minimal ? 1 : 6;
            var top = padding;
            var bottom = h - padding;
            var plotHeight = Math.max(1, bottom - top);
            var count = chart.points.length;
            var scaleMax = Math.max(chart.peakValue * 1.25, 1024);

            if (chart.showGrid && !chart.minimal) {
                ctx.lineWidth = 1;
                ctx.strokeStyle = chart.rgba(Kirigami.Theme.textColor, 0.10);
                for (var grid = 1; grid <= 3; ++grid) {
                    var gridY = top + plotHeight * grid / 4;
                    ctx.beginPath();
                    ctx.moveTo(0, gridY);
                    ctx.lineTo(w, gridY);
                    ctx.stroke();
                }
            }

            if (count < 2) {
                return;
            }

            var xs = [];
            var ysDown = [];
            var ysUp = [];
            for (var i = 0; i < count; ++i) {
                xs.push(count === 1 ? w / 2 : (i / (count - 1)) * w);
                var point = chart.points[i];
                ysDown.push(top + plotHeight - Math.min(1, (point.down || 0) / scaleMax) * plotHeight);
                ysUp.push(top + plotHeight - Math.min(1, (point.up || 0) / scaleMax) * plotHeight);
            }

            function trace(ys) {
                ctx.beginPath();
                ctx.moveTo(xs[0], ys[0]);
                for (var index = 1; index < count; ++index) {
                    var midX = (xs[index - 1] + xs[index]) / 2;
                    var midY = (ys[index - 1] + ys[index]) / 2;
                    ctx.quadraticCurveTo(xs[index - 1], ys[index - 1], midX, midY);
                }
                ctx.lineTo(xs[count - 1], ys[count - 1]);
            }

            function drawSeries(ys, color) {
                trace(ys);
                ctx.lineTo(xs[count - 1], bottom);
                ctx.lineTo(xs[0], bottom);
                ctx.closePath();
                var gradient = ctx.createLinearGradient(0, top, 0, bottom);
                gradient.addColorStop(0, chart.rgba(color, chart.minimal ? 0.0 : 0.30));
                gradient.addColorStop(1, chart.rgba(color, 0.02));
                ctx.fillStyle = gradient;
                ctx.fill();

                trace(ys);
                ctx.strokeStyle = chart.rgba(color, chart.minimal ? 0.9 : 1.0);
                ctx.lineWidth = chart.minimal ? 1 : 1.6;
                ctx.lineJoin = "round";
                ctx.lineCap = "round";
                ctx.stroke();

                if (!chart.minimal) {
                    ctx.beginPath();
                    ctx.arc(xs[count - 1], ys[count - 1], 2.2, 0, Math.PI * 2);
                    ctx.fillStyle = chart.rgba(color, 1.0);
                    ctx.fill();
                }
            }

            drawSeries(ysUp, chart.uploadColor);
            drawSeries(ysDown, chart.downloadColor);
        }
    }

    Text {
        visible: !chart.minimal && chart.peakValue > 0
        anchors.top: parent.top
        anchors.right: parent.right
        text: i18n("peak %1", Format.speed(chart.peakValue))
        color: Kirigami.Theme.textColor
        opacity: 0.45
        font: Kirigami.Theme.smallFont
    }
}
