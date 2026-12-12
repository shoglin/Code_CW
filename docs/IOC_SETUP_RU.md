# Что уже настроено в `.ioc` и как сгенерировать HAL

Содержимое `cube/ManipulatorF407.ioc` — подготовленная **конфигурация STM32CubeMX 6.x**, собранная по схеме платы STM32F407VGT6 (LQFP100). Файл создавался без запуска CubeMX, поэтому **его необходимо открыть и проверить в установленной версии CubeIDE/CubeMX до генерации**. Нельзя считать автогенерацию HAL или сборку ARM уже выполненными.

## Как открыть конфигурацию

1. Распаковать ZIP. В STM32CubeMX открыть `cube/ManipulatorF407.ioc` (File → Open Project). Или импортировать `.ioc` в STM32CubeIDE через **STM32 Project from an Existing STM32CubeMX Configuration File**.
2. Если программа предлагает обновить файл для своей версии — разрешить миграцию и сохранить копию. Проверьте `SYS → Debug = JTAG (5 pins)`: должны быть заняты PA13/PA14/PA15/PB3/PB4, поскольку у платы полный JTAG.
3. Проверить красные значки конфликтов (у TIM1 комплементарный канал PE12, у TIM3 независимые каналы PB0, PA6).
4. Проверить Clock Configuration: HSE 8 MHz, PLL 8/336/2/7, SYSCLK 168 MHz, APB1 42 MHz, APB2 84 MHz.
5. Проверить `Project Manager → Code Generator`: **Generate peripheral initialization as .c/.h files**, **Keep User Code**. Убедиться, что сохраняется именно `cube/` (там же, где .ioc).
6. В CubeMX нажать **GENERATE CODE**. Требуемые выходы — `cube/Core`, `cube/Drivers`, `cube/startup_stm32f407xx.s` и `cube/STM32F407VGTx_FLASH.ld` (названия могут немного отличаться в версии генератора).
7. Перейти в **корневую папку** нашего проекта (не `cube/`), выполнить:

   ```bash
   python tools/patch_cubemx_main.py
   cmake --preset stm32-debug
   cmake --build --preset stm32-debug
   ```

8. Получить `build/stm32/manipulator.elf`, `.hex`, `.bin`. Нужны **arm-none-eabi-gcc**, CMake, Ninja, STM32CubeF4 HAL/CMSIS.

## Согласованный pinout

| Пин | Назначение | Пин | Назначение |
|---|---|---|---|
| PE14 | TIM1_CH4 — PWM_M1 | PE13 | GPIO — DIR_M1 |
| PE12 | TIM1_CH3N — PWM_M2 | PE11 | GPIO — DIR_M2 |
| PB0 | TIM3_CH3 — PWM_M3 | PC5 | GPIO — DIR_M3 |
| PA6 | TIM3_CH1 — PWM_M4 | PA5 | GPIO — DIR_M4 |
| PC10 | USART3_TX | PC11 | USART3_RX |
| PC12 | GPIO — RS485_DIR | PE10 | GPIO — nFAULT_DRV_1 |
| PA4 | GPIO — nFAULT_DRV_2 | PC0–PC3 | ADC1_IN10..13 |
| PE9 | LED_ERROR | PE7 | LED_OK |
| PH0/PH1 | HSE 8 МГц | PA13/PA14/PA15/PB3/PB4 | JTAG 5 pins |

## Параметры, записанные в `.ioc`

- **ADC1:** 12 bits, scan 4 (IN10/11/12/13), continuous, DMA requests enabled; sampling 144 cycles; DMA2 Stream0 circular, halfwords, memory increment. Firmware uses buffer length 8 and callbacks half/full.
- **USART3:** 115200 baud, 8N1, PC10/PC11; DMA1 Stream1 RX circular (byte), DMA1 Stream3 TX normal (byte), USART3+DMA interrupts enabled.
- **TIM1:** upcount, PSC=0, ARR=8399 → 20 kHz; CH4 (PE14) + CH3N (PE12), both start with CCR=0. **CH3N polarity LOW**: check this option in GUI, then check zero duty at PE12 with an oscilloscope.
- **TIM3:** upcount, PSC=0, ARR=4199 → 20 kHz, CH1 PA6 and CH3 PB0, pulses 0.
- **GPIO outputs:** DIR/LED/RS485_DIR start LOW; nFAULT configured as inputs, **external pull-ups must exist on the hardware** if needed.
- **IWDG:** main configuration **disabled** on purpose for first bring-up; a separate variant `docs/ManipulatorF407_IWDG.ioc` configures IWDG (~5 sec nominal with LSI 32 kHz). To enable watchdog, load that variant into CubeMX, regenerate HAL into `cube/`, then compile `--preset stm32-watchdog-debug`. LSI frequency varies with temperature and voltage: timeout only approximate.

## Что пока НЕ является подтверждённым требованием платы

1. Фактическая полярность RS485_DIR, подтяжки nFAULT, уровни активности LED; проверить по Altium.
2. Параметры ПИД и физическая калибровка 4 потенциометров — в проекте сохранены безопасные значения. **До их задания PWM блокируется**.
3. Формат UART (пример `A5 5A LEN CMD DATA CRC16`), скорость 115200 и угловые пределы являются **временным протоколом/параметрами**, пока ведущий контроллер не согласован.
4. Отдельно проверить в графическом CubeMX: full JTAG, DMA Stream/Channel assignments, TIM1 CH3N и полярность, NVIC. Самостоятельно проверить импорт `.ioc` здесь невозможно — STM32CubeMX отсутствует.
5. `MX_DMA_Init()` должен вызываться раньше `MX_ADC1_Init()` и `MX_USART3_UART_Init()`; это записано в списке порядка инициализаций `.ioc`. Если CubeIDE изменит порядок после миграции, поправить его до запуска приложения.
6. Отсутствие токовых измерений в ПО намеренно: `nFAULT` читается через GPIO, аппаратные схемы защиты отвечают за ток.

## Проверка только логики, без микроконтроллера

```bash
cmake --preset host-debug
cmake --build --preset host-debug
ctest --preset host-debug --output-on-failure
```

Это проверяет **только** алгоритмы на ПК; не подтверждает корректность сборки ARM и электрические уровни на плате.
