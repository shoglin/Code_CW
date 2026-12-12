# Соответствие блок-схем `1(4).pdf` и файлов проекта

| Блок на структурной схеме | .h и .c | Основные входы / выходы |
|---|---|---|
| Основной программный цикл | app.h / app.c | Последовательные вызовы подпрограмм |
| Приём угловых уставок | uart_rx.h / uart_rx.c | ring DMA, `angle_set[4]`, `new_setpoint_flag`, `uart_status`, `response_request` |
| Обработка потенциометров | feedback.h / feedback.c | ADC1 DMA, `angle_actual[4]`, `angle_valid[4]`, `pot_status`, `feedback_updated`, `pot_status_updated` |
| Приём состояния драйверов | driver_monitor.h / driver_monitor.c | PE10, PA4, `driver_fault[2]`, `driver_status_updated` |
| Диагностика | diagnostics.h / diagnostics.c | UART / датчики / nFAULT, `diagnostic_flags`, `diagnostic_status_updated`, `diagnostic_cycle_counter`, `diagnostic_cycle_done` |
| Защита | protection.h / protection.c | `diagnostic_flags`, `control_enable[4]`, `driver_enable[4]`, `protection_status`, флаги изменений |
| ПИД | position_control.h / position_control.c | уставки, углы, `pwm_duty[4]`, `motor_dir[4]`, `control_cmd_valid`, счётчик |
| Формирование PWM/DIR | motor_outputs.h / motor_outputs.c | PWM / DIR / `driver_enable[4]`; безопасная смена направления |
| Формирование ответа | response.h / response.c | `response_request`, текущие углы и статус, `tx_frame_ready`, `tx_frame` |
| Передача через USART3 | uart_tx.h / uart_tx.c | `tx_frame`, `uart_tx_busy`, направление RS485 |
| Обработка завершения передачи | uart_tx.c / board_stm32.c | `HAL_UART_TxCpltCallback` → возврат RS485_RX, сброс busy |
| Сторожевой таймер | watchdog.h / watchdog.c | `control_cycle_counter`, `diagnostic_cycle_counter`; условное обновление IWDG |
| Периферия | board_if.h / board_stm32.c | HAL ADC/DMA/TIM/UART/GPIO/IWDG |
| Состояния/флаги | app_state.h / app_state.c | общие типизированные признаки |

## Принцип сброса флагов

- Долговременные состояния (`angle_valid`, `driver_fault`, `control_enable`,
  `driver_enable`, `diagnostic_flags`) остаются актуальными до изменения.
- `*_updated` выставляется при изменении/появлении данных, сбрасывается
  потребляющим модулем (PID, diagnostics, motor output, response).
- `*_cycle_done` устанавливается после выполненного цикла; счётчики
  увеличиваются независимо от наличия изменений. Watchdog контролирует
  **счётчики**, а не одноразовые флаги.
- `response_request` сбрасывается **только** после успешного формирования
  посылки; `tx_frame_ready` — после запуска DMA, `uart_tx_busy` — после
  USART `TC` через HAL callback.
