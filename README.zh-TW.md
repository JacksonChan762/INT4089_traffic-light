# INT4089 智慧交通號誌

[English](README.md) · **繁體中文** · [MIT 授權](LICENSE) · [開發紀錄](DEVELOPMENT_LOG.md)

Arduino Uno R3 控制兩條道路的六顆號誌 LED。你可以手動輸入兩道的等候車數，也可以用瀏覽器控制台和鏡頭計算模型車數。ESP32 透過 Wi-Fi 接收車數，再傳給 Uno。車輛較多的一道會在下次亮綠燈時獲得較長的通行時間。

小組報告的測試版本為 [v1.2.1](https://github.com/JacksonChan762/INT4089_traffic-light/releases/tag/v1.2.1)。下方提供的相機控制台下載版本為 **v1.3.0**。

[快速開始](#快速開始) · [下載](#下載瀏覽器相機控制台) · [接線](#硬體與接線) · [相機計數](#使用相機控制台) · [API](#esp32-http-api) · [驗證](#驗證)

![英文相機控制台辨識車流測試場，A 道 3 輛、B 道 2 輛](img/camera-counting-test-lab.png)

## 快速開始

1. 依[接線表](#硬體與接線)連接兩塊板與六顆 LED，再[編譯與燒錄韌體](#編譯與燒錄)。
2. [用手機設定 ESP32 的 Wi-Fi](#手機設定-wi-fi)，開啟設定頁顯示的 ESP32 網址。
3. [手動傳送車數](#使用-esp32-手動控制頁面)即可測試號誌。若要用鏡頭計數，請在同一網路的電腦上啟動[相機控制台](#下載瀏覽器相機控制台)。

## 下載瀏覽器相機控制台

Windows x64 使用 EXE 安裝程式。Linux 與 macOS 請選擇符合處理器的套件，再將整個壓縮檔解壓縮。各套件均包含 Python 與 OpenCV。 [GitHub Release v1.3.0](https://github.com/JacksonChan762/INT4089_traffic-light/releases/tag/v1.3.0)

| 平台 | 直接下載 | 啟動方法 |
| --- | --- | --- |
| Windows x64 安裝版 | [下載安裝程式 EXE](https://github.com/JacksonChan762/INT4089_traffic-light/releases/download/v1.3.0/TrafficLight-Camera-windows-x64-setup.exe) | 以一般 Windows 使用者帳戶執行安裝程式，完成後從開始功能表開啟 **Traffic Light Camera**。 |
| Linux x64 | [下載 tar.gz](https://github.com/JacksonChan762/INT4089_traffic-light/releases/download/v1.3.0/TrafficLight-Camera-linux-x64.tar.gz) | 在解壓後的資料夾開啟終端機，執行 `./start.sh`。 |
| Linux ARM64 | [下載 tar.gz](https://github.com/JacksonChan762/INT4089_traffic-light/releases/download/v1.3.0/TrafficLight-Camera-linux-arm64.tar.gz) | 在解壓後的資料夾開啟終端機，執行 `./start.sh`。 |
| macOS Apple Silicon | [下載 tar.gz](https://github.com/JacksonChan762/INT4089_traffic-light/releases/download/v1.3.0/TrafficLight-Camera-macos-apple-silicon.tar.gz) | 在解壓後的資料夾開啟 `Start.command`，或在終端機執行 `./Start.command`。 |
| macOS Intel | [下載 tar.gz](https://github.com/JacksonChan762/INT4089_traffic-light/releases/download/v1.3.0/TrafficLight-Camera-macos-intel.tar.gz) | 在解壓後的資料夾開啟 `Start.command`，或在終端機執行 `./Start.command`。 |

請用對應的 SHA-256 校驗碼驗證下載檔案。 [Windows 安裝程式校驗碼](https://github.com/JacksonChan762/INT4089_traffic-light/releases/download/v1.3.0/TrafficLight-Camera-windows-x64-setup.exe.sha256) · [Linux 與 macOS 套件校驗碼清單](https://github.com/JacksonChan762/INT4089_traffic-light/releases/download/v1.3.0/SHA256SUMS.txt)

## 硬體與接線

準備一塊 Arduino Uno R3、一塊可使用 GPIO16 和 GPIO17 的經典 ESP32-WROOM-32 開發板、一塊用於狀態回傳的 PCA9306 模組、兩條 USB 線、跳線、六顆低電流 LED（紅、黃、綠各兩顆）與六顆 **220 Ω** 電阻。若使用 ESP32-C3、S3、WROVER 或 ESP32-CAM，請先確認該板的腳位與 PlatformIO 開發板設定。

![Arduino Uno、ESP32 與麵包板上的兩組紅黃綠 LED](img/arduino-uno-esp32-breadboard.jpg)

照片展示六顆 LED 與控制板的原型配置。接線以以下連接表及實際模組製造商的電路圖為準，不應單憑照片推定接腳。

接線前先拔掉**兩塊板的 USB 電源**。每顆 LED 各用一顆 **220 Ω 電阻**。將 Uno 對應腳位經電阻接到 LED 陽極（長腳），再將陰極接到共地 GND。以下接法適用於單顆低電流 LED。

| 道路 | 紅燈 | 黃燈 | 綠燈 |
| --- | --- | --- | --- |
| A（南北向） | D2 | D3 | D4 |
| B（東西向） | D5 | D6 | D7 |

本報告的實物使用**雙向 UART 通訊、單通道電平轉換**：

- **ESP32 → Uno 指令路徑：**ESP32 **GPIO17 TX 直接連接 Uno D10 RX**，不經 PCA9306。Uno 韌體會關閉 D10 的內部上拉；不要在這條直連線加上 5 V 上拉。跳線應保持短距離，並在實際開發板上檢查邏輯電壓及接收可靠性。
- **Uno → ESP32 狀態回傳：**Uno **D11 TX 經一個 PCA9306 通道**連接 ESP32 **GPIO16 RX**。另一個電平轉換通道未使用。

兩塊板各由自己的 USB 線供電，所有 GND 共地，5 V 與 3.3 V 電源軌保持分開。**只使用指令控制、不回傳狀態**時，才把 Uno D11 和 ESP32 GPIO16 留空。這與「單通道電平轉換」不同：單通道配置仍有接通回傳線，因此仍可雙向通訊。

### 加入 UART 電平轉換器以查詢 Uno 狀態

**保留 GPIO17 直連 D10 的跳線。**僅使用一組配對的 PCA9306 訊號通道，將 Uno 的 5 V 狀態輸出轉換至 ESP32 的 3.3 V 輸入端。

| 連接項目 | 本實物配置 |
| --- | --- |
| 指令路徑：直連 | ESP32 **GPIO17 TX** → Uno **D10 RX**；9600 bps，不經轉換器 |
| 狀態回傳：經轉換 | Uno **D11 TX** → PCA9306 一個通道的高電壓訊號端 → 配對低電壓訊號端 → ESP32 **GPIO16 RX** |
| 常見通道名稱示例 | 經實際模組電路圖確認後：Uno **D11** → **SDA2**；**SDA1** → ESP32 **GPIO16** |
| 未使用通道 | 採用 SDA 通道時，**SCL1/SCL2** 不連接任何 UART 訊號 |
| 低電壓參考 | ESP32 **3V3** → 模組與 **VREF1** 對應的低電壓參考端 |
| 高電壓側參考／偏壓 | Uno **5V** → 模組指定的高電壓側供電／參考端；依其 **VREF2/EN** 偏壓電路連接 |
| 共地 | ESP32、Uno、轉換器及所有 LED 陰極連到同一 **GND** |
| 控制板供電 | 各自使用 USB；**不可將 5 V 與 3V3 電源軌直接相連** |

```text
ESP32 GPIO17 (TX) ------------------------------> Uno D10 (RX)
                    直連指令路徑，9600 bps

Uno D11 (TX) --> PCA9306 高電壓訊號端
                [只使用一組配對通道]
                PCA9306 低電壓訊號端 -----------> ESP32 GPIO16 (RX)

Uno GND = ESP32 GND = 轉換器 GND = LED 陰極共地
第二個 PCA9306 訊號通道未使用。
```

**模組接線注意：**PCA9306 有兩個訊號通道，但本配置只使用一個。`VREF1` 是低電壓參考；`VREF2` 與 `EN` 屬偏壓電路的一部分，並不是可以一概當作普通供電腳使用的裸晶片接腳。所需電阻及上拉可能已安裝在模組上。不要在未確認電路的情況下，把裸晶片 `VREF2` 直接接到 5 V。必須對照實際模組電路圖及 [Texas Instruments PCA9306 規格書](https://www.ti.com/lit/ds/symlink/pca9306.pdf)。不要對調高低電壓側，亦**不可把 Uno D11 直接接到 ESP32 GPIO16**。

以上記錄指定的短距離實驗配置，不代表所有 3.3 V／5 V 開發板組合都保證相容。課室使用前應檢查實際模組接腳、參考電壓、enable／bias 電路、訊號電壓及接收情況。通用接線示意圖不能代替所用模組的製造商電路圖。

## 編譯與燒錄

安裝 PlatformIO Core，或在 VS Code 安裝 PlatformIO IDE 擴充功能。首次編譯時需要透過網路下載工具鏈。開啟包含 `platformio.ini` 的專案資料夾，其中已分別定義 Uno 與 ESP32 的 Arduino 韌體環境。

在專案根目錄編譯兩個環境，並查看已連接的開發板序列埠。

```sh
pio run -e uno -e esp32
pio device list
```

先燒錄 Uno 韌體，確認 LED 能自行依序循環，再燒錄 ESP32 閘道韌體。將下列範例中的連接埠換成 `pio device list` 顯示的對應值。

```sh
pio run -e uno -t upload --upload-port /dev/cu.usbmodemXXXX
pio run -e esp32 -t upload --upload-port /dev/cu.usbserial-XXXX
```

Uno 韌體位於 [arduino_uno](arduino_uno)，號誌計時邏輯位於 [TrafficController.h](arduino_uno/TrafficController.h)。ESP32 以 Wi-Fi 用戶端模式加入與電腦相同的路由器，在區域網路上提供手動控制頁面，並將指令轉送給 Uno。 [ESP32 閘道韌體](esp32_gateway/esp32_gateway.cpp)

序列埠名稱因系統而異。Windows 使用實際分配的 COM 埠，Linux 使用實際的 `/dev/ttyUSB*` 或 `/dev/ttyACM*` 序列埠。

## 手機設定 Wi-Fi

1. 用手機連上 ESP32 熱點 **`TrafficLight-xxxxxx`**，密碼是 **`Traffic4089`**。ESP32 未儲存網絡設定，或約 12 秒內連不上已儲存的網絡時，便會開啟熱點。手機顯示熱點無法上網時，仍可保持連線。
2. 用手機瀏覽器開啟 [http://192.168.4.1](http://192.168.4.1)，輸入路由器的 **2.4 GHz** Wi-Fi 名稱和密碼，再按 **Connect and save**。ESP32 連線及取得 IP 位址後便會儲存資料。
3. 將手機切回路由器的 Wi-Fi，再開啟設定頁顯示的網址。ESP32 斷電重開或暫時斷線後會自動重連，成功連線約 30 秒後便會關閉設定熱點。

沒有路由器時，可以留在 ESP32 熱點，按 **Open traffic light controls and phase log**，直接在手機輸入車數或查看紀錄。相機辨識仍由電腦處理。 [USB 設定及相機指南](browser_camera/README.zh-TW.md#加入電腦的網路)

## 使用 ESP32 手動控制頁面

1. 為兩塊板供電，依上方「手機設定 Wi-Fi」將 ESP32 加入路由器的 2.4 GHz Wi-Fi；使用瀏覽器的裝置也要接入同一可互通的網路。也可使用 [USB Wi-Fi 設定方式](browser_camera/README.zh-TW.md#加入電腦的網路)。
2. 在瀏覽器開啟 ESP32 從 USB 序列監視器顯示的 `http://` 網址。監視器使用 115200 baud。輸入 `status` 可再次顯示網址。
3. 在 **Road A** 輸入 **3**，在 **Road B** 輸入 **1**，再按 **Apply and keep sending**。將頁面留在前景，以便每秒重新傳送數量。修改任一欄位後，再按一次相同的按鈕。
4. **Planned signal timing** 顯示預計的紅、黃、綠燈時間。此例中 A 道下一次綠燈為 **14 秒**，B 道則為 **10 秒**。傳送區會確認 ESP32 已收到指令。
5. 兩塊板更新韌體、**保留直連指令線**及接妥**單通道電平轉換回傳線**後，在 **Uno State** 按 **Check Uno state**。畫面顯示 Uno 最近回覆的燈號、本階段總時間與剩餘時間，以及下一次綠燈可用的有效車量或固定計時。頁面顯示時會定期查詢，按 **Stop checking Uno state** 即可停止。若狀態無法取得，檢查 D11 → 轉換器高壓側 → 配對低壓側 → GPIO16、參考／偏壓電路及共地。只接指令線時，仍可在 Uno 的 USB 序列監視器以 115200 baud 查看燈號與時間。
6. 按 **Restore fixed timing** 恢復固定時間。關閉頁面或斷線後，車量在最後有效更新後五秒過期；目前的階段繼續完成，其後開始的綠燈恢復基本時長。

## 使用相機控制台

1. 如要用相機點算車輛，請將電腦接到同一路由器，並在啟動程式按 Enter 開啟控制台。按 **Open camera** 並允許瀏覽器使用鏡頭。控制台找到一台 ESP32 時會自動配對。如果找到多台，請從 **Gateway** 選單選擇。
2. 鏡頭對準兩道等候區。按 **Select Road A** 和 **Select Road B** 分別畫框，清空兩道再按 **Capture empty background**。放回車輛後，等數字穩定再按 **Start sending camera counts**。也可以在 **Manual counts** 直接輸入數量。 [相機設定與校正指南](browser_camera/README.zh-TW.md#校正並傳送車輛數量)

![英文控制台，包含 ESP32 連線、相機及手動車數控制](img/camera-dashboard.png)

如需使用 Android 或 iPhone 鏡頭，讓手機加入同一台路由器，並依指南設定受信任的 HTTPS 憑證。在電腦啟動程式輸入電腦的區域網路 IPv4 位址，再用手機開啟電腦的 HTTPS 網址。 [手機鏡頭設定](browser_camera/README.zh-TW.md#從手機瀏覽器使用鏡頭)

![固定在腳架上的鏡頭對準顯示車流測試場的螢幕](img/camera-test-setup.jpg)

校正和測試期間，讓鏡頭與畫面保持固定。

傳送車數時請將頁面留在前景。按 **Open Traffic Light Test Lab (new tab)** 可用螢幕上的模型車測試鏡頭。模擬器會顯示預計時長，號誌循環啟動後也會顯示倒數。

### 查看燈號時間紀錄

**Light timing log** 顯示最近 60 個已完成的燈號階段，包括 Uno 開機後開始該階段的時間，以及實際持續秒數。關閉網頁後，ESP32 仍會繼續收集紀錄。任一塊板重新啟動後會重新記錄。請使用 v1.3.0 或更新版本的相機控制台、更新兩塊板的韌體，並接妥**直連指令線及一個經電平轉換的回傳通道**。這個實物配置的 UART 通訊是雙向的，但並非兩條訊號線都經電平轉換器。

## 號誌計時原理

Uno 啟動後，兩道紅燈先亮兩秒，之後重複 **A 綠燈 → A 黃燈 → 兩道紅燈 → B 綠燈 → B 黃燈 → 兩道紅燈**。黃燈固定三秒，兩道同時紅燈的間隔為兩秒。

每道綠燈的基本時間為 10 秒。如果某道車比另一道多，每多一輛就增加兩秒，最多以五輛計算。兩道車量相同時，各有 10 秒綠燈。Uno 在綠燈開始時決定該次時長，因此新收到的數量、過期的數量與固定時間指令會在下一次綠燈開始時生效。

## ESP32 HTTP API

| 請求 | 用途 |
| --- | --- |
| `GET /api/gateway` | 讀取配對用的閘道識別資料。 |
| `POST /api/counts` | 傳送兩道的車數。 |
| `POST /api/auto` | 恢復固定計時。 |
| `GET /api/state` | 查詢 Uno 的目前燈號及計時。 |
| `GET /api/phase-log` | 讀取已完成階段，最新的排在最前，時間以 Uno 測得的毫秒表示。 |

瀏覽器控制台與 ESP32 手動頁面使用相同的 API。一次使用一個介面傳送數量，讓它送出的數量持續生效。兩個欄位都接受 0 到 99 的十進位整數。`ns` 對應 A 道，`ew` 對應 B 道。

```http
POST /api/counts
Content-Type: application/x-www-form-urlencoded

ns=3&ew=1
```

ESP32 會透過 **GPIO17 直連 Uno D10** 的 9600 baud UART 路徑，將此例以 `C,3,1\n` 傳給 Uno。傳送 `POST /api/auto` 可恢復固定時間，對應的序列指令為 `A\n`。兩個指令中的 `\n` 都代表換行。

使用 `GET /api/state` 可即時向 Uno 查詢；Uno 回覆經 **D11 → 單一電平轉換通道 → GPIO16** 返回。成功時 API 以 JSON 回傳 `available`、`phase`、`duration_ms`、`remaining_ms`、`counts_fresh`、`ns` 與 `ew`。燈號階段依循環順序以 0 至 5 表示，0 為 A 道轉綠燈前的全紅。當 `counts_fresh` 為真時，所回傳的車量有效，可用來計算下一次綠燈的時間。Uno 未傳回有效資料時，此端點回傳 HTTP 503。

## 驗證

在專案根目錄編譯並執行控制器測試。

```sh
c++ -std=c++11 -Wall -Wextra -pedantic tests/controller_test.cpp -o /tmp/traffic-controller-test
/tmp/traffic-controller-test
```

可依[瀏覽器相機測試說明](browser_camera/README.zh-TW.md#在各平台測試控制台)執行合成影像和 HTTP 測試。

實際接上模型時，先讓 Uno 單獨執行，確認固定週期。接著連上 ESP32，試著設定 A 道三輛、B 道一輛，A 道下一次綠燈應持續 14 秒。在綠燈亮起時更改車量，確認目前的燈號仍會跑完。關閉傳送介面，等車量過期後，確認其後開始的綠燈恢復為 10 秒。整個週期中，任何時刻最多只有一道亮綠燈。

回傳線接妥後，檢查 **Uno State** 是否收到有效回覆；**Light timing log** 則只在符合上方版本要求時檢查。保存測試版本、方法及結果，不要把以上檢查清單當作已完成的測試紀錄。

## 授權

專案原始碼與文件採用 [MIT 授權](LICENSE)。隨附的 Python 執行環境與第三方函式庫各自適用其原有授權。

## 參考資料

- [Espressif Wi-Fi API](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/wifi.html)
- [Espressif WebServer 範例](https://github.com/espressif/arduino-esp32/blob/master/libraries/WebServer/examples/WebServer/WebServer.ino)
- [Arduino SoftwareSerial](https://docs.arduino.cc/learn/built-in-libraries/software-serial)
- [PlatformIO 原始檔篩選設定](https://docs.platformio.org/en/stable/projectconf/sections/env/options/build/build_src_filter.html)
- [Texas Instruments PCA9306 規格書，Rev. O](https://www.ti.com/lit/ds/symlink/pca9306.pdf)
