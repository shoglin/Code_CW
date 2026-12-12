# CubeMX: строго проверяемая конфигурация для STM32F407VGT6

> Прошивка рассчитывает на STM32CubeF4 HAL и на сгенерированные файлы в `cube/`.
> У текущей платы нет окончательно согласованной распиновки DE/RE по ADM2682E,
> калибровок, протокола и параметров ПИД. Эти сведения надо проверить до
> включения двигателей. В коде предусмотрены безопасные значения по умолчанию.

## 1. Проект и тактирование

- MCU: STM32F407VGT6, LQFP100.
- SYS → Debug = JTAG (5 pins) (занимает PA13/PA14/PA15/PB3/PB4).
- RCC HSE = Crystal/Ceramic Resonator, 8 MHz.
- PLL Source = HSE; PLLM=8; PLLN=336; PLLP=2; PLLQ=7;
  System Clock Mux = PLLCLK; AHB=/1, APB1=/4, APB2=/2.
- SYSCLK/HCLK=168 MHz; PCLK1=42 MHz; PCLK2=84 MHz; 48MHz clock=48 MHz.
- System timebase SysTick=1ms.

## 2. GPIO, TIM и UART/RS-485

| Порт | Функция | Примечание |
|---|---|---|
| PE14 | TIM1_CH4 (AF1) | PWM_M1 |
| PE12 | TIM1_CH3N (AF1) | PWM_M2, именно N; режим PWM1, OCNPolarity LOW |
| PB0 | TIM3_CH3 (AF2) | PWM_M3 |
| PA6 | TIM3_CH1 (AF2) | PWM_M4 |
| PE13, PE11, PC5, PA5 | GPIO_Output | DIR_M1..4; безопасное начальное состояние |
| PC10, PC11 | USART3_TX / RX (AF7) | RS-485 ADM2682E |
| PC12 | GPIO_Output | RS485_DIR; начально RX, проверить полярность |
| PE10, PA4 | GPIO_Input | nFAULT1/2, active low; проверить подтяжку платы |
| PE9, PE7 | GPIO_Output | LED_ERROR, LED_OK |
| PC0..PC3 | ADC1_IN10..IN13 | POT1..4 |

**КРИТИЧНО:** `TIM1_CH3N` — комплементарный выход. При PWM1 и обычной
активной-high N-полярности коэффициент сравнения CCR3=0 может давать HIGH
на PE12. Для безопасного нуля выбирай **OCNPolarity = LOW** для канала 3,
а в `Board_Init` код дополнительно выставляет инверсию полярности CH3N.
Перед включением драйвера обязательно проверь осциллографом, что
PWM=0 соответствует логическому нулю на всех четырёх выходах.

Пример 20 kHz PWM при указанных частотах:

- TIM1: Prescaler=0, Counter Period (ARR)=8399, CH4 PWM Generation, CH3N complementary PWM.
- TIM3: Prescaler=0, ARR=4199, CH1 and CH3 PWM Generation.
- Pulse/CCR каждого канала при инициализации = 0. TIM1_CH3N polarity = LOW.
- `HAL_TIM_PWM_Start()` используется для M1, M3, M4; `HAL_TIMEx_PWMN_Start()` — для M2.

## 3. ADC1 + DMA2

- 12-bit, scan 4 channels in order 10,11,12,13 (Ranks 1..4).
- Continuous Conversion = enabled; DMA Continuous Requests = enabled.
- DMA2 Peripheral-to-Memory, CIRCULAR, Memory/Peripheral data width HALFWORD.
- DMA buffer length **8**: два набора по 4 измерения (двойная буферизация
  через HT и TC callback; для прикладного модуля доступен снимок `adc_raw[4]`).
- Enable DMA HT/TC interrupts (обычно DMA2 Stream0 Channel0 для ADC1).
- ADC sampling time выбирать с учётом выходного сопротивления потенциометра.
- DMA initialization must occur before ADC start.

## 4. USART3 + DMA1

- Asynchronous, 8 data bits, no parity, 1 stop bit; скорость **115200 — пример**, согласовать с ведущим устройством.
- USART3_RX DMA1, CIRCULAR, buffer 256 bytes; USART3_TX DMA1, NORMAL.
- Для распространённой конфигурации RX DMA1 Stream1 Channel4,
  TX DMA1 Stream3 Channel4 (проверять доступность потоков в CubeMX).
- В NVIC разрешить `USART3 global interrupt`, а также соответствующие DMA1
  Stream IRQ. Это нужно в том числе для завершения последнего бита UART TX.
- В `stm32f4xx_it.c` должны вызываться `HAL_UART_IRQHandler(&huart3)`,
  `HAL_DMA_IRQHandler(huart3.hdmatx)` и `HAL_DMA_IRQHandler(huart3.hdmarx)`.
- В generated `usart.c`: DMA RX mode = CIRCULAR, DMA TX = NORMAL.
- Скорость выдачи команд должна исключать переполнение кольцевого буфера.

## 5. Генерация HAL-проекта

- Project Manager → **Generate peripheral initialization as .c/.h pairs** = YES:
  ожидаются `Core/Inc/{adc,dma,usart,tim,main}.h`, `Core/Src/main.c`.
- Toolchain/IDE может быть CMake или STM32CubeIDE; наш верхнеуровневый
  CMake использует исходники HAL и Core независимо от генератора.
- Generate Code в **отдельный каталог** `Manipulator_STM32F407_CMake/cube/`.
  Ожидается `cube/Core`, `cube/Drivers`, startup `.s` и `*FLASH.ld`.
- После генерации: `python tools/patch_cubemx_main.py`.
- Для целевой сборки нужен установленный `arm-none-eabi-gcc` и Ninja:
  `cmake --preset stm32-debug`, `cmake --build --preset stm32-debug`.
- Сейчас IWDG в CubeMX **не включать**, пока не настроен таймаут
  и не активирован `APP_ENABLE_IWDG=1` в CMake.

## 6. Пробный запуск на плате

До подключения питания двигателей проверить `RS485_DIR`, активный
уровень nFAULT, частоту и уровень каждого PWM, затем UART DMA, затем ADC,
потом защиту при обрыве связи и только после этого регуляторы.

Код не должен считаться проверенным на реальном STM32 до сборки ARM и теста
на железе. Host-тесты проверяют алгоритмы, но не регистры и разводку платы.
