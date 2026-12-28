# Release notes draft

Thanks to [@saudi2001](https://github.com/saudi2001) for [tracing a mouse capture loss during window resizing](https://github.com/NazarKaratash13/Porting-Solidworks-on-MacOS-in-Apple-Silicon/pull/36#issuecomment-8066206334). In [PR #50](https://github.com/NazarKaratash13/Porting-Solidworks-on-MacOS-in-Apple-Silicon/pull/50), he wrote the original win32u fix for `SetMenu(hwnd, NULL)` and added 17 regression checks. Subsequent project changes handle capture ownership, nested sizing loops and isolation between GUI threads.

## По-русски

Спасибо [@saudi2001](https://github.com/saudi2001) за [диагностику потери захвата мыши при изменении размера окна](https://github.com/NazarKaratash13/Porting-Solidworks-on-MacOS-in-Apple-Silicon/pull/36#issuecomment-8066206334). В [PR №50](https://github.com/NazarKaratash13/Porting-Solidworks-on-MacOS-in-Apple-Silicon/pull/50) он реализовал исходное исправление для `SetMenu(hwnd, NULL)` в win32u и добавил 17 регрессионных проверок. Позднее мы отдельно доработали смену владельца захвата, вложенные операции изменения размеров и изоляцию GUI-потоков.
