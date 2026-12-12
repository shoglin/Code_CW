#include "board_if.h"
#include "board_host.h"
#include "app.h"
#include "app_config.h"
#include <string.h>
static uint32_t now;
static uint16_t adc[4];
static bool adc_pending;
static bool fault[2];
static float duty[4];
static bool dir[4];
static uint8_t *rx_ptr;
static size_t rx_size, rx_pos;
static uint8_t tx_copy[APP_TX_FRAME_MAX];
static size_t tx_size;
static bool rs485_tx;
static unsigned watchdog_count;
void Board_Init(void) {
    for (unsigned i=0;i<4;i++){ duty[i]=0;dir[i]=false; }
    rx_ptr=NULL; rx_size=rx_pos=tx_size=0;
    fault[0]=fault[1]=false;
    adc_pending=false; rs485_tx=false; watchdog_count=0; now=0;
}
uint32_t Board_Millis(void){return now;}
void Host_AdvanceMs(uint32_t delta){now+=delta;}
void Board_SetRS485Tx(bool transmit){rs485_tx=transmit;}
bool Board_StartUartRxCircular(uint8_t *p,size_t n){rx_ptr=p;rx_size=n;rx_pos=0;return p && n;}
size_t Board_UartRxWritePos(size_t n){(void)n;return rx_pos;}
bool Board_StartUartTxDma(const uint8_t *p,size_t n){
    if (!rs485_tx || n>sizeof(tx_copy)) return false;
    memcpy(tx_copy,p,n);tx_size=n;return true;
}
void Host_InjectUartRx(const uint8_t *p,size_t n){
    if (!rx_ptr || !rx_size) return;
    for (size_t i=0;i<n;i++){rx_ptr[rx_pos]=p[i];rx_pos=(rx_pos+1)%rx_size;}
}
void Host_CompleteUartTx(void){APP_OnUartTxComplete();}
bool Host_LastTx(size_t *n,uint8_t *out,size_t cap){
    if (!tx_size || cap<tx_size) return false;
    *n=tx_size;memcpy(out,tx_copy,tx_size);return true;
}
void Host_SetAdcSamples(const uint16_t v[4]){memcpy(adc,v,sizeof(adc));adc_pending=true;}
bool Board_GetAdcSet(uint16_t out[4]){
    if(!adc_pending)return false;
    memcpy(out,adc,sizeof(adc));adc_pending=false;return true;
}
bool Board_RestartADC(void){return true;}
void Host_SetDriverFault(unsigned i,bool v){if(i<2)fault[i]=v;}
bool Board_ReadDriverFault(unsigned i){return i<2?fault[i]:true;}
void Board_SetMotor(unsigned i,float v,bool d){if(i<4){duty[i]=v;dir[i]=d;}}
float Host_MotorDuty(unsigned i){return i<4?duty[i]:0;}
void Board_RefreshIWDG(void){++watchdog_count;}
unsigned Host_WatchdogRefreshes(void){return watchdog_count;}
