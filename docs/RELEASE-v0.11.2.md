# SOLIDWORKS 2025 for Apple Silicon v0.11.2

- The window edge follows the pointer more reliably when SOLIDWORKS resets its menu during a drag.
- Drag the divider of the unpinned Task Pane to the right edge to leave just the tab icons. Click a tab to reopen the pane at its previous width.
- The Home tab can now render SOLIDWORKS Resources using Wine Gecko 2.47.4 when the runtime includes it. The launcher respects an existing Gecko path.

## Contributors

Thanks to [@saudi2001](https://github.com/saudi2001) for [tracing a mouse capture loss during window resizing](https://github.com/NazarKaratash13/Porting-Solidworks-on-MacOS-in-Apple-Silicon/pull/36#issuecomment-8066206334). In [PR #50](https://github.com/NazarKaratash13/Porting-Solidworks-on-MacOS-in-Apple-Silicon/pull/50), he wrote the original win32u fix for `SetMenu(hwnd, NULL)` and added 17 regression checks. Subsequent project changes handle capture ownership, nested sizing loops and isolation between GUI threads.

[Original commit by saudi2001](https://github.com/NazarKaratash13/Porting-Solidworks-on-MacOS-in-Apple-Silicon/commit/3424f009fd2cda57c89c9ff113807c11aa69b9de) · [Integration and follow-up work by NazarKaratash13](https://github.com/NazarKaratash13/Porting-Solidworks-on-MacOS-in-Apple-Silicon/pull/36)

**Apple M4, macOS 27.2.1, one Retina display.** The same Wine test passed 96/112 checks on v0.11.1, 104/112 with the original #36 and 112/112 with #50 added. The corresponding automated SOLIDWORKS resize results were 33/40, 34/40 and 40/40. The extended capture build passed 164/164 Wine checks. With the final window module we checked 16 edge and corner drags, all seven tabs, folding and reopening, and visible content on the Home tab. Automated drags do not cover every trackpad gesture or mixed-scale displays.

Close SOLIDWORKS and select **Check for Updates** in the launcher or download `SOLIDWORKS-2025-AppleSilicon-v0.11.2.dmg`. The app uses the project's signing certificate and has no Apple notarization.

## По-русски

- Край окна точнее следует за указателем, когда SOLIDWORKS сбрасывает меню во время перетаскивания.
- Потяните разделитель незакреплённой правой панели до правого края окна. Останутся только значки. Щелчок по вкладке вернёт панель к прежней ширине.
- Вкладка с домиком теперь показывает ресурсы SOLIDWORKS, если в комплект Wine входит Gecko 2.47.4. Лаунчер сохраняет уже заданный путь к Gecko.

### Авторы

Спасибо [@saudi2001](https://github.com/saudi2001) за [диагностику потери захвата мыши при изменении размера окна](https://github.com/NazarKaratash13/Porting-Solidworks-on-MacOS-in-Apple-Silicon/pull/36#issuecomment-8066206334). В [PR №50](https://github.com/NazarKaratash13/Porting-Solidworks-on-MacOS-in-Apple-Silicon/pull/50) он реализовал исходное исправление для `SetMenu(hwnd, NULL)` в win32u и добавил 17 регрессионных проверок. Позднее мы отдельно доработали смену владельца захвата, вложенные операции изменения размеров и изоляцию GUI-потоков.

[Исходный коммит saudi2001](https://github.com/NazarKaratash13/Porting-Solidworks-on-MacOS-in-Apple-Silicon/commit/3424f009fd2cda57c89c9ff113807c11aa69b9de) · [Интеграция и доработки NazarKaratash13](https://github.com/NazarKaratash13/Porting-Solidworks-on-MacOS-in-Apple-Silicon/pull/36)

**Apple M4, macOS 27.2.1, один экран Retina.** Один и тот же тест Wine прошёл 96 из 112 проверок на v0.11.1, 104 с исходным №36 и 112 с добавлением №50. В SOLIDWORKS эти сборки прошли 33, 34 и 40 из 40 автоматических перетаскиваний соответственно. Сборка с доработками захвата прошла 164 из 164 расширенных проверок Wine. С итоговым оконным модулем проверили 16 перетаскиваний за края и углы, все семь вкладок, сворачивание, возврат панели и содержимое вкладки с домиком. Автоматика не охватывает все жесты трекпада и мониторы с разным масштабом.

Закройте SOLIDWORKS и выберите в лаунчере «Проверить обновления» или скачайте `SOLIDWORKS-2025-AppleSilicon-v0.11.2.dmg`. Приложение подписано сертификатом проекта. Нотаризации Apple нет.
