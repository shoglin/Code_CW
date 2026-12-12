# Манипулятор 4DOF — STM32F407VGT6 / VS Code / CMake

Проект прошивки по структурной схеме и подпрограммам из `1(4).pdf`.
**C11, отдельные `.c/.h` для каждого программного модуля, CubeMX HAL,
CMake+Ninja, VS Code**. Параллельно доступна native-сборка для тестирования
алгоритмов без микроконтроллера.

## Файлы

```
include/               app.h, app_state.h, config, protocol, *.h модулей
src/                   app.c, app_state.c, *.c модулей
platform/stm32/board_stm32.c   STM32 HAL: TIM, ADC DMA, USART3 DMA, RS485, GPIO, IWDG
platform/host/         имитация платы для тестирования на ПК
tests/                 C11 тесты и демо
cmake/                 Arm GCC toolchain и HAL-сборка
.vscode/               настройки расширений VS Code и задач
cube/                  ГОТОВЫЙ ManipulatorF407.ioc; сюда CubeMX генерирует Core/ и Drivers/
docs/cubemx_checklist.md   настройки CubeMX по шагам
```

Модули: `uart_rx`, `uart_tx`, `response`, `feedback`, `driver_monitor`,
`diagnostics`, `protection`, `position_control`, `motor_outputs`, `watchdog`,
`protocol`, `app_state` и координация `app`.

## Немедленная проверка в VS Code (без STM32 и без HAL)

Установить CMake, Ninja, GCC/Clang, расширения CMake Tools и C/C++.
Открыть **корневой каталог проекта**. В терминале:

```sh
cmake --preset host-debug
cmake --build --preset host-debug
ctest --preset host-debug --output-on-failure
./build/host/manipulator_demo       # Linux/macOS
# Windows: .\\build\\host\\manipulator_demo.exe
```

В host-пресете симулируется калиброванная АЦП; для реальной STM32 эта
опция выключена. Демо и тесты не включают реальные двигатели.

## Реальная прошивка STM32 (после CubeMX)

1. Открыть готовый `cube/ManipulatorF407.ioc` в STM32CubeMX/CubeIDE и сверить настройки по
   `docs/IOC_SETUP_RU.md`. Это подготовленный вручную IOC, он ещё не валидирован
   в установленной версии CubeMX.
2. **Generate Code** рядом с `cube/ManipulatorF407.ioc` так, чтобы появились
   `cube/Core`, `cube/Drivers`, `cube/startup_stm32f407*.s`, `cube/*FLASH.ld`.
   STM32Cube HAL/CMSIS в ZIP не входят; их должен сгенерировать CubeMX.
3. В корне выполнить:

   ```sh
   python tools/patch_cubemx_main.py
   cmake --preset stm32-debug
   cmake --build --preset stm32-debug
   ```

4. Получить `build/stm32/manipulator.elf/.hex/.bin`.
   Требуется Arm GNU Toolchain `arm-none-eabi-gcc`, Ninja, CMake.

В `main.c` должно быть (скрипт вставляет автоматически в USER CODE):

```c
/* USER CODE BEGIN Includes */
#include "app.h"
/* USER CODE END Includes */
...
/* USER CODE BEGIN 2 */
APP_Init();
/* USER CODE END 2 */
...
/* USER CODE BEGIN 3 */
APP_RunOnce();
/* USER CODE END 3 */
```

После изменения `.ioc` можно регенерировать файлы в `cube/`; если CubeMX
затёр USER CODE (не должен), повторно запустить `patch_cubemx_main.py`.

## ВАЖНО: что требуется настроить, прежде чем запускать моторы

1. **Физические калибровки** четырёх потенциометров и углы, а также
   `APP_POT_CALIBRATION_READY=1` в target CMake **после** калибровки.
   Без этого `angle_valid[4]` ложны и PWM запрещён. Текущие числа в
   `include/app_config.h` — только пример, не утверждённые характеристики.
2. **ПИД:** `APP_PID_KP/KI/KD` сейчас нулевые. Сначала испытания с малой
   величиной PWM, потом подбор коэффициентов.
3. **Протокол UART** не дан в исходных материалах. Реализован ЯВНО
   пример протокола; он несовместим с любым реальным мастером, пока
   мастер не будет настроен под него либо проект не будет адаптирован.
4. **RS-485:** PC12=HIGH для передачи — предположение; проверить DE и /RE
   в фактической схеме ADM2682E, иначе поправить `Board_SetRS485Tx`.
5. **TIM1_CH3N (PE12):** комплементарный ШИМ! Обязательно см.
   `docs/cubemx_checklist.md` и проверка осциллографом PWM=0 на PE12.
6. **IWDG:** в исходниках `APP_ENABLE_IWDG=0`. Нельзя включать watchdog
   в CubeMX до настройки его обслуживания и периода аппаратного сброса.
7. Кольцевой USART RX использует позицию DMA/NDTR. Буфер может потерять
   байты, если главное приложение не опрашивает его достаточно часто
   или приходит больше команд, чем успевает обработать; промышленное
   решение требует счётчиков переполнения и/или очереди сообщений.
8. Начальная политика защиты консервативна: отсутствие связи, любая
   неисправность nFAULT или потенциометра отключает все PWM. Ошибочные
   CRC/неизвестные команды логируются, но не обязательно выключают моторы.
9. Переход на новое направление двигателя проходит через нулевой PWM
   с программной паузой 20 мс без блокирующего ожидания. Это не гарантирует
   электрического торможения и должно быть согласовано с драйвером.

## Пример формата UART-пакета, НЕ спецификация исходного ТЗ

```
A5 5A LEN CMD DATA[LEN] CRC_LO CRC_HI
```

CRC16/CCITT-FALSE (poly 0x1021, init 0xFFFF) от `LEN CMD DATA`.
`CMD_SET_ANGLES=0x01`: `LEN=16`, четыре float32 little-endian (градусы).
`CMD_TELEMETRY=0x81`: данные 35 байт: `request_cmd` (1), result (1),
`feedback_flags` (1: бит 0 — `telemetry_data_valid`, биты 1..4 — `angle_valid[4]`),
`angle_actual[4]` (16), `diagnostic_flags` (4), `protection_status` (4),
`pot_status` (4), `uart_status` (4). Реализация в `protocol.c` и `response.c`.
При корректной команде возвращается ответ; при недопустимом диапазоне — отказ.

## Согласование с архитектурой

`APP_RunOnce()` вызывает модули в том же порядке, что блок-схема.
В `app_state.h` сохранены `angle_valid[4]`, `pot_status`, `pot_status_updated`,
`control_cycle_done`, `diagnostic_cycle_done`, два счетчика, разрешения
`control_enable[4]` и `driver_enable[4]`, `control_cmd_valid`, а также
`response_request`, `tx_frame_ready`, `uart_tx_busy`.

### Что реально проверено

Native-сборка GCC и CTest на Linux. **Не проверено:** сборка ARM, работа
CubeMX HAL на конкретной плате, сигналы двигателя, соответствие протоколу
реального ведущего устройства. Проект — работающая и тестируемая основа,
не готовая к безопасному движению прошивка.


## Готовая конфигурация CubeMX (добавлено)

- `cube/ManipulatorF407.ioc` — конфигурация тактирования, JTAG, ADC1+DMA2,
  USART3+DMA1, TIM1/TIM3 (включая PE12 CH3N), GPIO и NVIC.
- `docs/IOC_SETUP_RU.md` — порядок открытия, генерации HAL и проверочный лист.
- `docs/ManipulatorF407_IWDG.ioc` — вариант для включения IWDG только после
  первой отладки; ему соответствует CMake preset `stm32-watchdog-debug`.

**Не путать:** весь прикладной C-код уже есть, но HAL/CMSIS и startup/linker
создаются STM32CubeMX на пользовательском компьютере. Здесь CubeMX и ARM GCC не
установлены, поэтому валидировать импорт `.ioc` и прошивку на железе нельзя.
