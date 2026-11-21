// remote_log.c — Live-Logs über WLAN (TCP Port 23)
//
// Der esp_log-Hook kopiert die Zeile nur in einen Ringpuffer (kurze kritische Sektion, blockiert
// nie); ein eigener Task sendet sie an die TCP-Clients. Früher rief der Hook send() direkt auf —
// auch aus dem TCP/IP-Thread heraus (z.B. DHCP-Log beim Hotspot-Beitritt), der dann auf sich
// selbst warten konnte, und ein kurzzeitig voller Sendepuffer wurde als „Client weg" gewertet.
#include "remote_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "lwip/sockets.h"
#include <string.h>
#include <stdio.h>
#include <errno.h>

#define LOG_PORT      23
#define MAX_CLIENTS   2
#define RB_SIZE       4096

static int s_clients[MAX_CLIENTS];
static vprintf_like_t s_orig_vprintf;
static char s_rb[RB_SIZE];
static volatile int s_head = 0, s_tail = 0;        // head = Schreib-, tail = Leseposition
static volatile int s_nclients = 0;
static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;

// esp_log-Hook: Zeile in den Ringpuffer (voll → älteste Daten werden überschrieben), dann Original.
static int log_vprintf(const char *fmt, va_list ap)
{
    if (s_nclients > 0) {
        char buf[256];
        va_list ap2;
        va_copy(ap2, ap);
        int len = vsnprintf(buf, sizeof(buf), fmt, ap2);
        va_end(ap2);
        if (len > (int)sizeof(buf) - 1) len = sizeof(buf) - 1;
        if (len > 0) {
            portENTER_CRITICAL(&s_mux);
            for (int i = 0; i < len; i++) {
                s_rb[s_head] = buf[i];
                s_head = (s_head + 1) % RB_SIZE;
                if (s_head == s_tail) s_tail = (s_tail + 1) % RB_SIZE;   // Überlauf: Ältestes verwerfen
            }
            portEXIT_CRITICAL(&s_mux);
        }
    }
    return s_orig_vprintf ? s_orig_vprintf(fmt, ap) : 0;
}

// Sende-Task: leert den Ringpuffer an alle verbundenen Clients.
static void sender_task(void *arg)
{
    char out[512];
    while (true) {
        int n = 0;
        portENTER_CRITICAL(&s_mux);
        while (s_tail != s_head && n < (int)sizeof(out)) {
            out[n++] = s_rb[s_tail];
            s_tail = (s_tail + 1) % RB_SIZE;
        }
        portEXIT_CRITICAL(&s_mux);
        if (n == 0) { vTaskDelay(pdMS_TO_TICKS(50)); continue; }
        for (int i = 0; i < MAX_CLIENTS; i++) {
            int fd = s_clients[i];
            if (fd < 0) continue;
            int off = 0, tries = 0;
            while (off < n && tries < 20) {            // max. ~1 s auf einen langsamen Client warten
                int sent = send(fd, out + off, n - off, MSG_DONTWAIT | MSG_NOSIGNAL);
                if (sent > 0) { off += sent; continue; }
                if (sent < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) { tries++; vTaskDelay(pdMS_TO_TICKS(50)); continue; }
                off = -1; break;                       // echter Fehler → Client weg
            }
            if (off < n) {                             // Fehler oder dauerhaft blockiert → trennen
                s_clients[i] = -1;
                close(fd);
                portENTER_CRITICAL(&s_mux); s_nclients--; portEXIT_CRITICAL(&s_mux);
            }
        }
    }
}

static void server_task(void *arg)
{
    int listen_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listen_sock < 0) { vTaskDelete(NULL); return; }
    int opt = 1;
    setsockopt(listen_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_addr.s_addr = htonl(INADDR_ANY),
        .sin_port = htons(LOG_PORT),
    };
    if (bind(listen_sock, (struct sockaddr *)&addr, sizeof(addr)) != 0 ||
        listen(listen_sock, 1) != 0) {
        close(listen_sock);
        vTaskDelete(NULL);
        return;
    }

    while (true) {
        struct sockaddr_in src;
        socklen_t sl = sizeof(src);
        int c = accept(listen_sock, (struct sockaddr *)&src, &sl);
        if (c < 0) { vTaskDelay(pdMS_TO_TICKS(100)); continue; }

        int slot = -1;
        for (int i = 0; i < MAX_CLIENTS; i++) if (s_clients[i] < 0) { slot = i; break; }
        if (slot < 0) { close(c); continue; }   // alle Slots belegt
        const char *hello = "\r\n*** iHub-Pro Remote-Log verbunden ***\r\n";
        send(c, hello, strlen(hello), MSG_NOSIGNAL);
        s_clients[slot] = c;
        portENTER_CRITICAL(&s_mux); s_nclients++; portEXIT_CRITICAL(&s_mux);
    }
}

esp_err_t remote_log_start(void)
{
    for (int i = 0; i < MAX_CLIENTS; i++) s_clients[i] = -1;
    s_orig_vprintf = esp_log_set_vprintf(log_vprintf);
    xTaskCreate(server_task, "remote_log", 4096, NULL, 4, NULL);
    xTaskCreate(sender_task, "rlog_tx",    3072, NULL, 3, NULL);
    return ESP_OK;
}
