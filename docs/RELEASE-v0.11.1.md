# SOLIDWORKS 2025 for Apple Silicon v0.11.1

On Retina displays, SOLIDWORKS could sometimes stop resizing halfway across the desktop. When several Wine processes started together, one could read the display settings before another had finished writing them. WineMac now shares the settings only once they are complete.

Thanks to [saudi2001](https://github.com/saudi2001) for [finding the race and contributing the WineMac patch and test](https://github.com/NazarKaratash13/Porting-Solidworks-on-MacOS-in-Apple-Silicon/pull/36#issuecomment-8074458001).

**Tested on Apple M4 with macOS 27.2.1.** With a diagnostic delay, the previous driver reported 1800 × 1169 at 192 DPI. The patched driver reported the expected 3600 × 2338. Both versions passed the ordinary cold starts on this Mac. The new driver also passed with Retina turned off. [Test method and results](../experiments/native-arm64-fex/ui-lab/tests/retina-startup/README.md).

The signed DMG and ZIP contained identical apps. We verified the update signature with the key from v0.11.0 and ran the display probe and 32-bit and 64-bit installer fixtures with the packaged engine.

**Limits.** The separate issue where a quick drag can end a little short of the pointer remains open. Testing covered Wine display APIs on one screen. We did not test a SOLIDWORKS session, mixed-scale monitors, live display changes or installation through the updater for this version.

Close SOLIDWORKS, then select **Check for Updates** in the launcher or download `SOLIDWORKS-2025-AppleSilicon-v0.11.1.dmg`. The app uses the project's signing certificate and has no Apple notarization.

## По-русски

На экранах Retina окно SOLIDWORKS иногда удавалось растянуть только до середины рабочего стола. При одновременном запуске нескольких процессов Wine один из них мог прочитать настройки экрана, пока другой ещё их записывал. Теперь WineMac открывает доступ к настройкам после завершения записи.

Спасибо [saudi2001](https://github.com/saudi2001) за [диагностику, патч WineMac и тест](https://github.com/NazarKaratash13/Porting-Solidworks-on-MacOS-in-Apple-Silicon/pull/36#issuecomment-8074458001).

**Проверка на Apple M4 с macOS 27.2.1.** Когда мы искусственно задержали запись, предыдущий драйвер показал 1800 × 1169 при 192 DPI. С патчем получили ожидаемые 3600 × 2338. При обычном холодном запуске на этом Mac обе версии прошли проверку. Новый драйвер также прошёл тест с отключённой Retina. [Методика и результаты](../experiments/native-arm64-fex/ui-lab/tests/retina-startup/README.md).

В DMG и ZIP лежат одинаковые подписанные приложения. Проверили подпись обновления ключом из v0.11.0. С движком из ZIP прошли тест экрана и установка тестовых программ x86 и x64.

**Ограничения.** При быстром перетаскивании край окна всё ещё может немного отставать от указателя. Это отдельная ошибка. Проверили данные экрана в Wine на одном дисплее. В этой версии не проверяли сеанс SOLIDWORKS, мониторы с разным масштабом, смену экрана на ходу и установку обновления через лаунчер.

Закройте SOLIDWORKS и выберите **Проверить обновления** в лаунчере или скачайте `SOLIDWORKS-2025-AppleSilicon-v0.11.1.dmg`. Приложение подписано сертификатом проекта. Нотаризацию Apple оно не проходило.
