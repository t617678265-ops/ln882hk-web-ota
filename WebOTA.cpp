#include <Arduino.h>
#include <WebServer.h>
#include <Update.h>
#include "WebOTA.h"

static WebServer server(80);

// Полностью универсальная тема для VS Code (PlatformIO) и Arduino IDE
static const char* indexHTML = R"rawliteral(
<!DOCTYPE html>
<html lang="ru">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>LN882HK OTA Sandbox</title>
    <style>
        body { background-color: #1e222b; color: #f0f2f5; font-family: -apple-system, BlinkMacSystemFont, sans-serif; display: flex; justify-content: center; align-items: center; height: 100vh; margin: 0; }
        .container { background-color: #242936; padding: 35px; border-radius: 14px; box-shadow: 0 12px 30px rgba(0, 0, 0, 0.25); text-align: center; max-width: 380px; width: 100%; border: 1px solid #2e3445; }
        h2 { margin-top: 0; color: #f0f2f5; font-size: 22px; font-weight: 500; }
        p { color: #90a4ae; font-size: 14px; margin-bottom: 25px; }
        .drop-zone { position: relative; background-color: #1a1d26; color: #b0bec5; padding: 22px 15px; border-radius: 8px; margin-bottom: 22px; border: 1px dashed #78909c; overflow: hidden; }
        .drop-zone:hover { background-color: #202430; border-color: #90a4ae; }
        .drop-zone input[type="file"] { position: absolute; top: 0; left: 0; width: 100%; height: 100%; opacity: 0; cursor: pointer; }
        .file-selected { color: #ffe0b2; font-weight: 500; }
        .btn { background-color: #a5d6a7; color: #2e4a31; border: none; padding: 13px 24px; border-radius: 8px; font-size: 15px; font-weight: 600; cursor: pointer; width: 100%; box-shadow: 0 4px 20px rgba(165, 214, 167, 0.25); transition: all 0.25s ease; }
        .btn:hover { background-color: #81c784; box-shadow: 0 6px 24px rgba(165, 214, 167, 0.45); transform: translateY(-1px); }
        .btn:disabled { background-color: #2e3445; color: #546e7a; cursor: not-allowed; box-shadow: none; border: 1px solid #374151; transform: none; }
    </style>
</head>
<body>
    <div class="container">
        <h2>LN882HK Web-OTA</h2>
        <p>Страница обновления прошивки</p>
        <form method="POST" action="/update" enctype="multipart/form-data">
            <div class="drop-zone">
                <!-- Универсальный текст-подсказка -->
                <span id="file_name">Перетащите прошивку (.uf2 или .bin) или кликните</span>
                <!-- Фильтр изменен: теперь принимает и .uf2, и .bin -->
                <input type="file" name="update" id="file_input" accept=".uf2,.bin" onchange="document.getElementById('file_name').innerHTML = this.files[0].name; document.getElementById('file_name').className = 'file-selected'; document.getElementById('submit_btn').disabled = false;">
            </div>
            <input type="submit" value="Загрузить прошивку" class="btn" id="submit_btn" disabled onclick="this.value='Загрузка...';">
        </form>
    </div>
</body>
</html>
)rawliteral";

static String currentOtaPath = "/";
static String currentReturnPath = "/";

void initWebOTA(const char* routePath, const char* returnPath) {
    currentOtaPath = String(routePath);
    currentReturnPath = String(returnPath);

    server.on(routePath, HTTP_GET, []() {
        server.send(200, "text/html; charset=utf-8", indexHTML);
    });

    server.on("/update", HTTP_POST, []() {
        server.sendHeader("Connection", "close");
        
        String refreshURL = "<head><meta http-equiv='refresh' content='7;URL=" + currentReturnPath + "'></head>";
        String errorRedirect = "<a href='" + currentOtaPath + "' style='color:#90a4ae;'>Назад</a>";
        
        server.send(200, "text/html; charset=utf-8", Update.hasError() ? 
            "<body style='background:#1e222b;color:#ef9a9a;text-align:center;padding-top:50px;font-family:sans-serif;'><h2>Ошибка обновления прошивки!</h2>" + errorRedirect + "</body>" : 
            refreshURL + "<body style='background:#1e222b;color:#a5d6a7;text-align:center;padding-top:50px;font-family:sans-serif;'><h2>Успешно! Перезагрузка розетки...</h2><p style='color:#90a4ae;'>Перенаправление произойдет автоматически.</p></body>");
        
        delay(1000);
        ESP.restart();
    }, []() {
        HTTPUpload& upload = server.upload();
        if (upload.status == UPLOAD_FILE_START) {
            if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {}
        } else if (upload.status == UPLOAD_FILE_WRITE) {
            if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {}
        } else if (upload.status == UPLOAD_FILE_END) {
            if (Update.end(true)) {}
        }
    });

    server.begin();
}

void tickWebOTA() {
    server.handleClient();
}
