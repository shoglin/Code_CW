#!/usr/bin/env python3
"""Static check of IOC text; DOES NOT replace STM32CubeMX import/validation."""
from pathlib import Path
p=Path(__file__).resolve().parents[1]/'cube'/'ManipulatorF407.ioc'
d={}
for line in p.read_text(encoding='utf-8').splitlines():
    if line.startswith('#') or '=' not in line: continue
    k,v=line.split('=',1)
    if k in d: raise SystemExit(f'ERROR duplicate key {k}')
    d[k]=v
checks={
 'Mcu.CPN':'STM32F407VGT6',
 'RCC.HSE_VALUE':'8000000','RCC.PLLM':'8','RCC.PLLN':'336',
 'RCC.PLLQ':'7','RCC.SYSCLKFreq_VALUE':'168000000',
 'RCC.APB1Freq_Value':'42000000','RCC.APB2Freq_Value':'84000000',
 'PC10.Signal':'USART3_TX','PC11.Signal':'USART3_RX',
 'PE14.Signal':'S_TIM1_CH4','PE12.Signal':'TIM1_CH3N',
 'PB0.Signal':'S_TIM3_CH3','PA6.Signal':'S_TIM3_CH1',
 'TIM1.OCNPolarity_3':'TIM_OCNPOLARITY_LOW',
 'TIM1.Period':'8399','TIM3.Period':'4199',
 'Dma.ADC1.0.Instance':'DMA2_Stream0',
 'Dma.ADC1.0.Mode':'DMA_CIRCULAR',
 'Dma.USART3_RX.1.Instance':'DMA1_Stream1',
 'Dma.USART3_RX.1.Mode':'DMA_CIRCULAR',
 'Dma.USART3_TX.2.Instance':'DMA1_Stream3',
 'Dma.USART3_TX.2.Mode':'DMA_NORMAL'
}
for key,value in checks.items():
    if d.get(key)!=value: raise SystemExit(f'FAIL {key}: {d.get(key)!r} expected {value!r}')
for i in range(4):
    for key in [f'ADC1.Channel-{i}'+chr(92)+'#ChannelRegularConversion',f'ADC1.Rank-{i}'+chr(92)+'#ChannelRegularConversion']:
        if key not in d: raise SystemExit(f'Missing {key}')
print(f'OK: {len(checks)} configuration checks; {len(d)} IOC parameters. Open in STM32CubeMX to verify native import.')
