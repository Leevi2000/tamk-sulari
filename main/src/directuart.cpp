#include "directuart.h"
#include "soc/uart_struct.h" // UART0 register struct - DIRECT REGISTER CONTROL

namespace {
const uint32_t kUart0TxFifoDepth = 128; // UART0's TX FIFO size on ESP32-S3 (mem_conf tx_size default)

// --- DIRECT REGISTER CONTROL: UART0 TX FIFO ---
void DirectUart0WriteByte(uint8_t b) {
    while (UART0.status.txfifo_cnt >= kUart0TxFifoDepth) {
        // busy-wait for room in the hardware TX FIFO
    }
    UART0.fifo.val = b; // pushes one byte straight into the TX FIFO register
}
} // namespace

void DirectUart0WriteString(const char* text) {
    for (const char* p = text; *p != '\0'; p++) {
        DirectUart0WriteByte((uint8_t)*p);
    }
}
