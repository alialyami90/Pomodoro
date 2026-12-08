Services that turn chips into simple events: clock (SNTP + PCF85063; the RTC holds UTC and local time
comes from a saved POSIX TZ rule), storage (NVS blobs), sound (I2S), lid sensor (hall switch on GPIO18,
active low) and the Wi-Fi setup portal ("herbarium-setup"). Display and touch drivers live in `src/board/`.
