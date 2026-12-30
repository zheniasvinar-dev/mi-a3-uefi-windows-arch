# Mi A3 / Windows ARM64: дослідження та аудит

Дата: **2026-10-29 UTC**. Робоча папка: `/root/Documents/Codex/2026-10-25-autonomous-development-task-renegade-project-uefi`.

**Оновлення після фізичного тесту v37, 2026-10-29:** фото підтвердили `ACPI\PRP0001\0`, started=0, problem=28, без service, wpeinit exited=0. Compatible IDs містять `ACPI\CLS_0001&SUBCLS_0009&PI_01`, але не очікуваний generic model ID `ACPI\CC_010901`. **Виявлено конкретний блокер вибору драйвера.** Це спростовує попереднє очікування, що одного `_CLS` достатньо для цієї версії StorUFS. Див. розділ 12; первісна матриця нижче збережена як стан до фізичного тесту.

**Оновлення v38/v39:** явний CID фізично прийнято; v38 показує `service=storufs`, started=0/problem=10. Прив'язка виправлена, ініціалізація контролера ще не працює. v39 з ізольованою зміною UFS IRQ на Level записана в boot_b; її фізичний результат очікується. Див. розділ 13.

**Поточне оновлення v40/v41:** фото v41 підтверджує `ProblemStatus=0xC0000182`, service=storufs, started0/problem10, LegacyBusType17, правильні boot MMIO/IRQ388, generic UfsInstall і відсутній FeatureFlags. Це узгоджується з відтвореною на exact ARM64-коді гіпотезою раннього MMIO-selection failure; live miniport state ще не захоплений. v41 установлено й перевірено після повторного монтування;81 тест PASS, GPT/BCD незмінні, firmware залишається v39. **Роботу зупинено на прохання власника**, після останнього фото операцій із телефоном не виконувалося. Див. розділ17; попередні позначки очікування нижче історичні.

**Висновок первісного аудиту:** встановлена Windows справді доходила до ядра, але native-доступ до UFS не підтверджений. Повна причина `0x7B` ще не встановлена. Додаткова знахідка — необґрунтований вибір Edge для IRQ UFS/USB: recovery друкує Edge також за відсутності програмної ознаки Level; це не вимірювання GIC. Драйвер `storufs`, його generic ACPI-прив'язка та `Start=0` уже є в образі. Перезапис Windows або встановлення випадкового драйверпака зараз не мають доказового обґрунтування.

На цьому етапі виконано лише роботу на ПК. Телефон, GPT, BCD, ESP, `win`, `boot_b` та наявні образи/бекапи не змінювалися. Нові докази збережено в `logs/research-audit-2026-10-29/`. Патчі IRQ підготовлено окремими файлами, **не застосовано до робочої прошивки**.

## 1. Як встановлено фактичний стан

Рівні доказів у цьому звіті: **Факт** — зафіксований фізичний результат або прочитані байти; **Код** — властивість конкретної реалізації; **Гіпотеза** — пояснення, яке ще потребує розділювального тесту. Компіляція не підвищує гіпотезу сумісності до факту.

Прочитано `README.md`, `STATUS.md`, `HARDWARE_ANALYSIS.md`, `FULL_WINDOWS_PREPARATION.md`, `WINDOWS_BOOT_PROGRESS.md`, `WINDOWS_DRIVER_STATUS.md`, `USB_WINDOWS_PROGRESS.md`, `USB_RELATED_PLATFORMS.md`, `KNOWN_ISSUES.md`, `RECOVERY.md`, `BUILD.md`; зіставлено їх з історією Git, маніфестами, журналами встановлення, фото та поточним кодом.

На початку кореневий репозиторій був чистим: гілка `port/laurel-sprout-sm6125`, HEAD `12201e5110afacb8af01aca334dea1a500e8c827` від 2026-10-27. Останні зміни фіксують послідовно підготовку, повне читання записаного Windows-розділу, BSOD та встановлення діагностики v37. Переглянуто вкладені репозиторії; їх ревізії не перемикалися.

| Компонент | Перевірена ревізія |
| --- | --- |
| `edk2-msm` | `ecab71841fedd8247fe9cd489b30868ba23be82d` |
| Джерело firmware v36 | `fbe59b8`; наступні зміни до HEAD стосуються host-скриптів і WinPE-діагностики, не UFS/DSDT firmware |
| EDK2 | `e7aac7fc137e247edad22f7ee53b9a1fba227397` |
| edk2-platforms | `982212662c71b6c734b7578526071d6b78da3bcc` |
| SimpleInit | `5e7e2a660618f4ce54ca742a1c92739d59eefefa` |
| EFI_Binaries | `d097b8a8bf3641e5e0c8b36ef1ac9d7cc1a0bd94` |
| Точний downstream Mi A3 | `sources/laurel-kernel`, `d3766fc8cda2d96de2850faa9ce58e5a37ea9f9c` |
| Mu-Qcom | `da65a559b38756bb7fac8be07b399634a27ff0be` |
| WOA-Drivers, лише дослідження | `524346372da2091e905164841317f35c35947a82` |

Повний список — `submodule-revisions.txt`, стан основних checkout — `repository-state.json` у каталозі аудиту. Два неініціалізовані підмодулі, OpenSBI та Installer, не потрібні цим перевіркам. Раніше наявні 31 невідстежуваний `.d` у вкладеному Brotli збережені.

Застарілі твердження не можна використовувати як поточний статус:

| Документ | Що вже спростовано пізнішими доказами |
| --- | --- |
| `RECOVERY.md` | Заголовок про recovery/v22 і незаписані пізніші збірки — історичний |
| `USB_WINDOWS_PROGRESS.md` | Заголовок v30 і відсутність розгорнутої повної Windows |
| `BUILD.md` | 51 тест, старе середовище Kali та ранні версії firmware |
| `FULL_WINDOWS_PREPARATION.md` | Ранні абзаци про неперевірений запуск; пізніший результат — 0x7B |
| `WINDOWS_DRIVER_STATUS.md` | Нижні абзаци про невстановлений новіший WIM; v37 уже записаний і перевірений |
| `HARDWARE_ANALYSIS.md` | Називання USB Edge «перевіреною корекцією» лише за `/proc/interrupts`; див. розділ 4 |

## 2. Підтверджені досягнення і остання конфігурація

Телефон — Mi A3 / `laurel_sprout`, SM6125, 4 ГБ RAM, 64 ГБ UFS; зареєстрований serial `a085d4d6d474`, останній журнал слота — `b`. Це збережений стан, а не нове опитування телефона.

| Шлях | Фактичний результат | Чого це не доводить |
| --- | --- | --- |
| BootShim → PrePi → DXE | UEFI, дисплей, Shell | Коректність усіх ACPI/DMA ресурсів |
| SimpleInit | Графічне меню, фізичні кнопки, вихід із клавіатури кнопками | Сенсорний ввід або USB HID |
| UEFI storage | Читання UFS, GPT, ESP та файлів завантаження | Роботу native `storufs` після ExitBootServices |
| Linux | Власний діагностичний PID 1, повторюваний ALIVE/uptime | Native UFS, мережу, тач, багатопроцесорність або всі runtime services |
| WinPE ARM64 | Графічний CMD, 8 процесорів | Доступ до системного розділу повної Windows |
| Повна Windows 10 Pro ARM64 19045.3803 | Ядро → BSOD `INACCESSIBLE_BOOT_DEVICE` | Запуск робочого столу; його **не було** |

Фото `logs/photos/v36-full-windows-inaccessible-boot-device.jpg` і `artifacts/v36-full-windows/hardware-observation.json` узгоджуються. `0x7B` означає недоступність boot device, але саме по собі не визначає, чи винні enumeration, ініціалізація HCI, DMA або шлях тому. [Microsoft: bug check 0x7B](https://learn.microsoft.com/en-us/windows-hardware/drivers/debugger/bug-check-0x7b--inaccessible-boot-device).

Основні артефакти:

| Об'єкт | Значення / доказ |
| --- | --- |
| `artifacts/windows-full-volume/windows-ntfs.img` | 25,769,807,872 байти; SHA256 `4e1cd3913f6b7c310f8ea6f372e6bbe2afbf939070ff65615cd666f311c85b89` |
| Повний readback `win` | Журнал підтверджує збіг з цим SHA256; у цьому аудиті 24 ГіБ повторно не читалися |
| Firmware v36 boot image | SHA256 `abb2f00eb4f6b98c12aedf6a20ecdc5349814e75850c862a3b7249362307e6db` |
| GPT `win` | `sda17`, LBA 7161850..13453306, 4096 байт/сектор |
| GUID `win` | `6326bfc3-950d-43cc-8aa5-7d50fe4de05f` |
| GUID диска | `00a8f150-8c8a-821e-6f6a-27dc41ae86ce` |
| v37 diagnostic WIM | SHA256 `7b7e2c26590e73143d2ab74c78901b4b1c716fb4c61f2e85e55a25b63378ccf3` |
| Поточний збережений BCD | SHA256 `eac747dd654411c9bc20d2156dec92c1c9a594500232e35fb2c6534fac8c163f`; тимчасово default WinPE, обидва записи збережені |

`logs/full-windows-install-journal.json`, `logs/v37-winpe-storage-update.json`, `logs/v37-bcd-selection.json` підтверджують запис і readback. **v37 — оновлення WinPE, не нова firmware:** воно використовує v36 з експериментальним native UFS ACPI. Фізичного результату v37 у нових повідомленнях, фото чи журналах не знайдено. Відсутність результату не означає ані PASS, ані FAIL.

## 3. Межа, на якій перестає діяти доказ UEFI storage

```text
ABL: PHY / живлення / clocks / можливий SMMU стан
  → InheritedUfsDxe → NonDiscoverable PCI I/O façade
  → UfsPciHcDxe / UfsPassThruDxe → SCSI LUN → Block I/O → GPT / ESP
  → bootmgfw → winload: завантаження ядра, SYSTEM і boot drivers
  → ExitBootServices: завершення firmware storage services
  → ACPI enumeration + boot-start storufs / storport
  → власні reset / link / DMA / IRQ → LUN → GPT → NTFS → boot volume
```

До ExitBootServices Windows loader може читати через firmware. WinPE після завантаження WIM працює з RAM-диска `X:`. Тому і живий CMD WinPE, і успішне читання WIM сумісні з повною відсутністю native UFS у Windows.

### Що перевірено в образі

Із WIM витягнуто лише SYSTEM, `storufs.inf`, `storufs.sys`. Додатково `ntfscat` **лише читанням** перевірив ці три файли безпосередньо в підготовленому NTFS-образі: їх SHA256 збігаються з витягнутими файлами (`applied-storage-files.json`). Це не припущення про однаковість WIM та застосованого тому.

- SYSTEM: `Select\Current=Default=1`; `ControlSet001\Services\storufs`: `Start=0`, `Type=1`, правильний ImagePath, `ErrorControl=1`; `StartOverride` відсутній.
- `DriverDatabase\DeviceIds\ACPI\CC_010901` містить `storufs.inf` з асоціацією `01ff0000`.
- `[Generic.NTarm64]` INF явно підтримує `ACPI\CC_010901`; `UfsInstall.Services` призначає `storufs`; StartType 0 задається самим inbox INF. Відсутність LoadOrderGroup не є нашим відхиленням від цього INF.
- У WinPE також є Start 0 і та сама generic-прив'язка. Це доводить наявність можливості вибору драйвера, **не факт його запуску** на телефоні.
- Драйвери різні: native `10.0.19041.3636`, WinPE `10.0.19041.1`. Їх SHA256 відповідно `575b0e8d93a7787871418830693d59e1c997de840ac00f208722ea22bfbc0472` і `93b7c0df46f569bf76d9c7ee57e59e20f508a82227f7b4d34433fbf674c977b1`. Джерело: реальний VS_FIXEDFILEINFO та INF, `storufs-versions.json`.

Inbox StorUFS підтримує boot з UFS, але це не обіцянка підтримки Qualcomm PHY та конкретної інтеграції SM6125. [Microsoft: StorUFS](https://learn.microsoft.com/en-us/windows-hardware/drivers/storage/storufs-feature-support).

Секція INF `UfsQualcomm8996Install.HW.AddReg` додає `FeatureFlags=0x40000000`, `HSSeries=2`. Її існування **не обґрунтовує** підміну `_HID` на `QCOM24A5`: спочатку потрібні ревізія контролера, зміст quirks і результат generic-шляху. Відсутній `storufs` або його звичайний demand-start тепер низькопріоритетні пояснення.

### Геометрія, GPT і BCD

Незалежна перевірка `ntfs-bcd-gpt.json`: NTFS OEM/signature правильні, сектор і кластер 4096, hidden sectors 7161850 збігаються з first LBA GPT, MFT/MFTMirr у межах тому, резервний boot sector збігається з основним. GUID диска/розділу незалежно декодовано з native BCD та зіставлено з GPT — збіг.

NTFS total sectors 6291456 при розмірі розділу 6291457 секторів сам по собі не є доказом пошкодження: останній сектор містить резервний boot sector. Немає підстав переформатовувати 4Kn як 512 байт або міняти GUID. Водночас ці перевірки не встановлюють, які LUN і sector size реально представить Windows; номер `PhysicalDrive0` не можна заздалегідь ототожнювати з Android `sda`.

## 4. ACPI та нова знахідка щодо IRQ

Розглянуто `edk2-msm/Silicon/Qualcomm/sm6125/AcpiTables/Dsdt.asl` і `Drivers/InheritedUfsDxe/InheritedUfsDxe.c` тієї ж платформи.

| Властивість | Поточний UFS0 | Оцінка |
| --- | --- | --- |
| `_HID`, `_UID` | `PRP0001`, 0 | Стабільна ідентичність; PRP0001 сам по собі не є Windows-драйвером |
| `_CID` | Не заданий | Generic matching очікується через `_CLS`; його реальний Compatible ID ще треба побачити |
| `_CLS` | `{1,9,1}` | Клас UFS; очікується `ACPI\CC_010901`, але формування ID на телефоні ще не спостерігали |
| `_STA` | 0x0F тільки при NVS magic 0x55465349 | Перед EBS нуль; при невдалому handoff пристрій прихований |
| `_CRS` MMIO | 0x04804000 / 0x3000 | Збігається зі std UFSHCI exact DT; окремий PHY не описаний тут |
| `_CRS` IRQ | GSIV 388, Edge/High/Exclusive | Номер підтверджений, режим Edge не доведений |
| `_CCA` | 0 | Оголошена некогерентність; не описує SMMU чи DMA address limit |
| `_DSD` | compatible `qcom,ufshc` | Linux-властивість не реалізує Windows Qualcomm-specific callbacks |

Нормативні джерела: [Microsoft namespace objects](https://learn.microsoft.com/en-us/windows-hardware/drivers/bringup/device-management-namespace-objects), [ACPI 6.4 device configuration](https://uefi.org/htmlspecs/ACPI_Spec_6_4_html/06_Device_Configuration/Device_Configuration.html), [Linux PRP0001 enumeration](https://docs.kernel.org/firmware-guide/acpi/enumeration.html). Висновок про очікуваний Compatible ID — з цих контрактів та нашого `_CLS`; підтвердженням буде його фактичний вивід v37.

### Чому `/proc/interrupts` не доводить Edge

Exact live DT: UFS `<0 0x164 0>` = SPI 356 + 32 = GSIV **388**; USB `<0 255 0>` = **287**. Остання комірка обох — **0, IRQ_TYPE_NONE**, а не явний rising-edge. Recovery друкує `mpm-gic 388 Edge` / `GICv3 287 Edge`.

У **точному downstream commit `d3766fc8…`**, `kernel/irq/proc.c`, `show_interrupts()`, рядок 600, слово обирається тільки через `irqd_is_level_type()`. У `include/linux/irq.h`, рядки 286–288, ця функція перевіряє програмний біт `IRQD_LEVEL`. Якщо біта немає, надрукується Edge — без читання GICD_ICFGR. `irqdomain.c` та `gic-v3.c` також підтверджують проходження unspecified flags. Це встановлений дефект попереднього обґрунтування, **ще не встановлена електрична причина BSOD**.

На противагу цьому, upstream Linux **v6.17 / `e5f0a698b34ed76002dc5cff3804a61c80233a7a`** явно задає для SM6125 обидва IRQ як `IRQ_TYPE_LEVEL_HIGH`: `arch/arm64/boot/dts/qcom/sm6125.dtsi`, вузли `ufs_mem_hc` і `usb3_dwc3`. [Закріплений SM6125 DT](https://github.com/torvalds/linux/blob/e5f0a698b34ed76002dc5cff3804a61c80233a7a/arch/arm64/boot/dts/qcom/sm6125.dtsi).

Підготовлено **два незалежні** варіанти: `research/patches/ufs-level-irq.patch` і `usb-level-irq.patch`. Вони змінюють лише тип одного IRQ та пояснювальний коментар. Їх `git apply --check` і компіляція реального DSDT пройшли; декодовані ExtendedInterrupt flags: UFS 0x03→0x01, USB 0x0B→0x09; MMIO/IDs незмінні. Не слід одночасно змінювати обидва IRQ у першому фізичному порівнянні.

Для остаточного визначення режиму потрібні правильна інтеграційна специфікація або read-only GICD_ICFGR для цих GSIV на працюючій базовій системі. Значення `/proc` чи успішна компіляція AML їх не замінюють. Наявний `test_native_ufs_acpi.py` перевіряє поточні Edge-байти; він не є незалежним доказом правильності Edge. При прийнятті Level потрібно змінити і очікуваний контракт цього тесту.

## 5. Ранжовані гіпотези 0x7B

Порядок — пріоритет перевірки з огляду на наявні докази та вартість тесту, а не числова ймовірність.

| Пріоритет / гіпотеза | За | Проти / межа | Результат, який розділить варіанти |
| --- | --- | --- | --- |
| 1. Неправильні IRQ/resources блокують native I/O | Edge обрано за некоректним тлумаченням recovery; upstream SM6125 Level; UEFI polling може працювати без native IRQ | Фізичний ICFGR не прочитаний; 0x7B сам не доводить втрату IRQ | v37 PnP/диски; потім UFS-only Level A/B з тією самою ОС |
| 2. UFS0 не перелічений через `_STA` / момент readiness | Gate стає ненульовим тільки в EBS callback; HCE=0 ховає пристрій навіть якщо native driver міг би його ввімкнути | ОС може вперше оцінювати `_STA` уже після callback; фактична послідовність не записана | Наявність `ACPI\PRP0001`, CLS IDs; NVS/HCS/HCE до/на EBS у разі відсутності вузла |
| 3. `storufs` обраний, але generic init/reset несумісний з Qualcomm | Немає native PHY/clock/power callbacks; downstream має vendor pre/post-HCE і link startup, quirks за ревізією | Успадкований стан може зберігатися; справжньої помилки запуску драйвера ще немає | `service=storufs`, problem Code 10/NTSTATUS, HCI/PHY стан, відсутні LUN |
| 4. DMA / SMMU / coherency / адреси >4 ГБ | `_CCA=0`, немає IORT для SM6125; UEFI має окрему DMA реалізацію, Windows — власну | Не встановлено активної трансляції або фактичного DMA fault; 32-bit workaround не перевірений | CAP/64-bit capability, ring адреси, SMMU fault/stream config, той самий read з контрольованою DMA політикою |
| 5. Native boot identity відрізняється від firmware device path | Firmware корінь — vendor device path; ACPI окремо описує UFS0 | Windows може зіставити GPT інакше; поки невідомо, чи взагалі є native диск | WinPE native читає саме GPT `win`, але встановлена ОС і далі 0x7B |
| 6. Вибір LUN/4Kn/GPT/NTFS або пошкодження | Native Windows може бачити іншу геометрію/LUN; потрібне читання конкретного розділу | Повний SHA запису, boot files, BCD GUID і NTFS структура вже перевірені | Native geometry + GPT layout + читання NTFS boot sector потрібного GUID |
| 7. Драйвер відсутній/не boot-start | Типовий клас причин 0x7B | Конкретні SYSTEM, INF, SYS та DriverDatabase перевірені; звичайна відсутність спростована | Лише реальний PnP binding/boot log може показати іншу причину невибору |

### Readiness та handoff

`InheritedUfsEntry()` відхиляє недоступний HCI, Version поза 0x100..0x400, HCE disabled або HCS device absent. При успіху створює EBS event; помилка реєстрації контролера закриває event. `UfsExitBootServices()` лише читає HCS/HCE та публікує magic з cache writeback/fence — не виконує reset або дискові записи. NVS PortState зарезервований. Очевидної накладки цієї адреси на heap не знайдено.

Проте «контролер увімкнений зараз» і «контролер фізично існує та доступний native driver» — різні умови. Поточний gate їх змішує, а фази/причини відмови не зберігає. **План:** спочатку виміряти gate/фази, потім за потреби розділити presence і readiness. Не прибирати перевірки доступності MMIO й не робити безумовний `_STA=0x0F` без доказу безпечного ownership.

У переглянутому EDK2 UFS stack не знайдено EBS callback, який сам гарантовано вимикає HCE; Stop при disconnect існує. Тому твердження «сам EDK2 обов'язково вимикає UFS на EBS» зараз не підтверджується. Потрібен фазовий знімок, а не припущення про порядок callback.

### Qualcomm HCI / PHY / живлення

Точний downstream `drivers/scsi/ufs/ufs-qcom.c`: `ufs_qcom_hce_enable_notify()`, `ufs_qcom_power_up_sequence()`, `ufs_qcom_enable_lane_clks()`, `ufs_qcom_link_startup_notify()`, `ufs_qcom_advertise_quirks()`. Там є окрема послідовність reset/PHY/lane clocks і, зокрема, quirk broken HCI version для major 2. Не відомо, яка гілка потрібна реальному контролеру цього телефона.

Потрібні CAP/VER/vendor revision, HCE/HCS, IS/IE, UIC error/status, UTRL/UTMRL base/run/doorbell та результат link startup. HCE=1 і HCS device-present не доводять, що native reset, командні черги та IRQ працюють. На ПК фізичні значення не вигадувалися.

Коректний приклад порівняння IP: Linux v6.17 прив'язує **SM6115 і SM6125 UFS PHY до одного `sm6115_ufsphy_cfg`**, одного lane і V2 PCS layout, `qmp_ufs_of_match_table[]`. Це підстава дослідити саме цей PHY-код, але не копіювати весь BSP іншого SoC. [Закріплений QMP PHY driver](https://github.com/torvalds/linux/blob/e5f0a698b34ed76002dc5cff3804a61c80233a7a/drivers/phy/qualcomm/phy-qcom-qmp-ufs.c).

### DMA / SMMU / кеші

Upstream SM6125 DT описує apps SMMU-500 та stream IDs UFS **0x200**, USB **0x100**. Exact live UFS-вузол не містить `iommus`; з цього не випливає ні ввімкнення, ні вимкнення secure/успадкованої трансляції. У порту немає завершеного IORT/SMMU опису цих пристроїв.

EDK2 `NonDiscoverablePciDeviceIo.c`, `NonCoherentPciIoMap()` / AllocateBuffer / Unmap, робить окремі cache maintenance та за певних умов bounce нижче 4 ГБ. Успіх цього шляху не доводить native DMA Windows. `_CCA=0` описує coherency, а не stream ID або address width. IORT описує зв'язки та обмеження DMA, але сама таблиця не є реалізацією PHY чи мініпорта. [ARM IORT DEN0049E.b](https://documentation-service.arm.com/static/60461025ee937942ba301887?token=).

Водночас твердження «Windows взагалі не підтримує некогерентний DMA» не підтверджене: Microsoft документує cache handling у DMA API. [DMA operations interface v3](https://learn.microsoft.com/en-us/windows-hardware/drivers/kernel/version-3-of-the-dma-operations-interface). Потрібні реальний fault або порушений контракт конкретного драйвера. Без цього не слід міняти `_CCA` на 1 чи глобально вимикати SMMU.

### Boot identity

`MdeModulePkg/Library/NonDiscoverableDeviceRegistrationLib/NonDiscoverableDeviceRegistrationLib.c`, `RegisterNonDiscoverableMmioDevice()`, створює `HW_VENDOR_DP` з `gEdkiiNonDiscoverableDeviceProtocolGuid`, типом ресурсу і base address. Наш caller не зберігає отриманий handle. `NonDiscoverablePciDeviceDxe` встановлює emulated PCI I/O на той самий handle; це не справжній PCI root і не заміна шляху на ACPI.

UEFI задає правила відповідності ACPI HID/UID для non-enumerable пристроїв з `_CRS`. Наш vendor-корінь не забезпечує явної відповідності UFS0. [UEFI 2.10, Device Path, 10.3.3/10.4.2](https://uefi.org/specs/UEFI/2.10/10_Protocols_Device_Path_Protocol.html).

Це кандидат на окрему мінімальну зміну **тільки після підтвердження native дисків у WinPE**: зберегти handle; до підключення дочірніх LUN встановити відповідний ACPI Expanded HID path з узгодженим UID; перевірити відмову/cleanup і повний шлях до GPT partition. Не підмінювати рядок `PRP0001` вигаданим числовим EISA ID та не перепідключати вже відкриті диски без плану ownership.

## 6. USB: живлення є, робочого HID ще немає

Фізичні віхи: OTG VBUS отримано; після HS-only QSCRATCH fix HC переходить у running, бачить хаб. v34 WinPE запускає USBXHCI, root hub і зовнішній hub без PnP problem; HID nodes і key presses залишаються нульовими. Це звужує збій до downstream enumeration/transfer, а не доводить відсутність Windows USBXHCI.

Ресурси: DWC3/xHCI 0x04E00000; xHCI CRS 0x8000, GSIV 287; QUSB2 PHY 0x01613000; GCC 0x01400000; QSCRATCH_GENERAL_CFG 0x04EF8808; PMI632 Type-C/VBUS через SPMI. DWC3 ID на діагностиці — 0x5533330A. `UsbHost.c` повторює exact downstream `dwc3-msm.c` POST_RESET HS-only mux sequence: gate PIPE, вибір UTMI + software PHYSTATUS, затримки, ungate. Це виправлення має фізичне підтвердження v31→v33.

Але підготовка досі успадковує PHY/power/частину clocks, виставляє host mode та захищено вмикає VBUS. Це не повна cold init або Windows Type-C/charging policy. Після EBS інший драйвер може переініціалізувати DWC3, а залишені UEFI transfers/rings не повинні залишатися активними. Порівнювати Windows слід із чистим стартом без попереднього native USB menu test.

Хаб складається з `1A86:809D` hub, `1A86:5394` vendor/Ethernet і `1A86:8084` mass-storage. Їх присутність не означає, що користувач підключив флешку. Клавіатура в recovery — **C0F4:01F5, low-speed**; recovery також має disconnect/error -71, тому сигнал/кабель/живлення ще не виключені.

Повідомлення EDK2 про непідтримуваний multi-TT саме по собі не є причиною: `Xhci.c` виставляє MTT=0, а `UsbBusDxe/UsbHub.c` пояснює default single-TT configuration multi-TT hubs. У знімку вибраний hub interface 09/00/01, тоді як device protocol 02 може означати multi-TT capability. Далі треба перевіряти конкретні TT hub/port fields, LS speed, EP0 MPS=8, reset/route/STALL/error, а не просто вмикати MTT.

Черга дій після storage: спершу стабільний direct OTG keyboard або контрольований powered-hub A/B з тією самою firmware; потім low-speed enumeration і slot/TT contexts; окремо USB-only Level IRQ A/B. Підтримка HID класом Windows вимагає спершу створеного USB child/interface. [Microsoft HID PnP](https://learn.microsoft.com/en-us/windows-hardware/drivers/hid/plug-and-play-support). Встановлення keyboard INF не створить відсутній low-speed пристрій.

## 7. Touch та карта решти залежностей

FT3518, IC ID **0x5452**, vendor I2C 0x38; GENI **0x04A88000/0x4000**, reset TLMM GPIO87, IRQ GPIO88, 720×1560, 10 контактів. Linux virtual IRQ232 не можна переносити в ACPI як GSIV. FT3518 не показаний як стандартний HID-over-I2C; `_HID=PNP0C50` без реального HID descriptor/transport було б неправдивим описом.

`drivers/LaurelTouch` походить від [WOA FocalTechTouch](https://github.com/WOA-Project/FocalTechTouch), commit `5d4605da3d6f8721be4baa0599e6bc8b56b2d300`. Реальний адаптований parser читає 63 байти, перевіряє контакти/ID/межі та не публікує частково зіпсований кадр. **KMDF SYS не зібраний**, Windows GENI SPB та TLMM GPIO transport не реалізовані. Root-only development INF не є hardware driver pack.

Потрібний ланцюг: GENI clock/reset/power → SPB controller driver → ACPI I2cSerialBus connection → FT3518 identity/read/reset → GPIO controller/interrupt → KMDF/HID reports → Windows input. Наявність SpbCx/GpioClx не замінює драйвер контролера. [Microsoft SPB](https://learn.microsoft.com/en-us/windows-hardware/drivers/spb/spb-controller-drivers), [GPIO](https://learn.microsoft.com/en-us/windows-hardware/drivers/gpio/gpio-driver-support-overview).

| Функція | Що підтверджено / джерело | Мінімальні залежності та реалістичний статус |
| --- | --- | --- |
| Storage | UEFI read; native Windows не доведена | ACPI → StorUFS/Storport → PHY/clocks/reset/IRQ/DMA → LUN/GPT/NTFS; головний блокер |
| USB keyboard/mouse | VBUS, HC, hub; нема HID | PHY/clock mux, LS/TT transfers, IRQ/DMA, clean handoff; найкоротший потенційний шлях до вводу |
| Touch | FT3518 decoder host-tested | GENI/TLMM controller drivers, ACPI connections, power/reset, KMDF build/signing; значно більше роботи за parser |
| Дисплей/GPU | GOP/boot framebuffer працює; live DT KGSL chipid 0x06010000 (Adreno 610) | WDDM/KMD+UMD, IOMMU, GPU/display clocks/regulators, panel/DSI; GPU acceleration не підтверджена |
| Wi-Fi / BT | Live DT: `qcom,icnss`, `qca,wcn3990` | Точний silicon/firmware/board data, shared memory, remoteproc/QMI, regulators, BT transport, Windows miniports; DT не дорівнює runtime probe |
| Звук | Live DT sound: trinket-qrd, bolero, WCD937x nodes | ADSP firmware/APR/GLINK, LPASS, codec/SoundWire/MI2S, routing, clocks, Windows audio stack; окремої перевіреної Windows реалізації немає |
| Батарея/зарядка | PM6125 + PMI632, SMB5; обмежений OTG SPMI доступ | SPMI ownership/IRQ, charger/fuel gauge/ADC, ACPI battery+thermal, suspend/resume policy; VBUS enable не доводить штатну зарядку |
| CPU/power/sleep | WinPE бачить 8 CPU | PEP/RPM/SCM, cpuidle/DVFS, regulators, timer wake/thermal; кількість CPU не доводить правильне енергокерування |

Таблиця описує також невиконані залежності, а не список готових драйверів. Наприклад, ginkgo має той самий SM6125, але `Mu-Qcom/Platforms/Xiaomi/ginkgoPkg/AcpiTables/DSDT.dsl` описує **SDC1/EMMC, QCOM24BF, 0x04744000**, не наш UFS. Його storage рецепт не переноситься на Mi A3. У закріпленому Mu-Qcom `Status.md` для laurel розділи UEFI UFS=PASS та Windows Boot/UFS=FAIL відокремлені; статус іншого порту не гарантує нашу Windows.

Офіційний [WOA-Drivers](https://github.com/edk2-porting/WOA-Drivers) містить багато двійкових компонентів з інших Qualcomm платформ; для кандидата потрібні exact Hardware ID, version/interface ABI, MMIO/IRQ, firmware, power dependencies і доступний ARM64 пакет. Однієї назви Snapdragon або перейменування INF недостатньо. Драйверпаки в цьому аудиті не встановлювалися.

## 8. Дефекти нашого коду та внесені точкові виправлення

### Виправлено на ПК, без розгортання

1. **`test.sh`: неправильний Python import path.** Звичайний `./test.sh` відтворив три `ModuleNotFoundError: laurelctl`; 69 тестів discover включали ці помилки імпорту. Додано шлях `edk2-msm/scripts` до PYTHONPATH зі збереженням наявного значення. Після цього реально виконано **79 тестів, PASS**, а не приховано помилки/пропущено нові модулі.
2. **`drivers/LaurelTouch/src/report.c`, `ReportUpdateLocalObjectCache()`: signed shift UB.** MAX_TOUCHES=32, тому `1 << i` доходить до i=31 навіть при порожньому кадрі. UBSan відтворив помилку на незміненій функції. Сім масок змінено на `1u << i`. Новий `test-report-cache.py` компілює справжню функцію та структури; перевіряє idle, слот31, release/cleanup, десять контактів і повторне використання слота.
3. **`drivers/LaurelTouch/Include/hid.h`: maximum-contact feature не вміщав значення.** HID descriptor оголошував Logical Maximum=2, тоді як GetFeature повертає default `PTP_MAX_CONTACT_POINTS=10`. Встановлено цей спільний macro замість 2. `test-hid-caps.py` розгортає реальні C descriptor macros та декодує HID items; до правки відтворив 2 проти 10, після — PASS 10. [Microsoft touchscreen collection requirements](https://learn.microsoft.com/windows-hardware/design/component-guidelines/touchscreen-required-hid-top-level-collections).

Два поля Contacts у hybrid input report самі по собі не є доказом максимуму два пальці; у цій правці їх не змінено. Ці виправлення не реалізують GENI transport, не замінюють WDK build і не доводять фізичний тач.

### Знайдено, але production firmware/діагностику поки не змінено

- Непідтверджене пояснення Edge IRQ і тести, що закріпили його байти — підготовлені ізольовані AML patch variants.
- EBS-only readiness gate не розрізняє presence, ownership та HCE-enabled; бракує фазової діагностики.
- Vendor root device path не забезпечує явний ACPI HID/UID contract — окремий кандидат після доказу native дисків.
- `tools/WinPE/usb-diag.c` робить inventory протягом 30 секунд, але не чекає гарантованого завершення wpeinit. Негативний inventory при `[WPEINIT] running` може бути передчасним.
- Потім `disks()` синхронно викликає CreateFile/DeviceIoControl/ReadFile; 30 секунд не є timeout цих I/O. Зависання на надрукованому маркері не можна трактувати як «усі диски відсутні».
- v37 не виводить CM problem NTSTATUS, GPT partition GUID/layout чи boot sector саме `win`; read PASS першого сектора будь-якого PhysicalDrive недостатньо для native boot-volume acceptance.

Мінімальне наступне покращення діагностики, якщо v37 не дасть достатніх даних: bounded очікування wpeinit з окремим результатом timeout; CM problem NTSTATUS; disk layout та target GPT GUID; read-only NTFS boot sector target; deadline/стан для кожної I/O операції з явно неповним результатом при зависанні. Без reset, format, raw writes і без автоматичного редагування BCD.

## 9. Виконані перевірки та їх межі

Середовище аудиту: Ubuntu 26.04.1, GCC 15, Clang/LLVM 21, ACPICA 20251212, AArch64 cross-GCC та QEMU user. Встановлено потрібні інструменти з офіційних Ubuntu пакетів, без оновлення/видалення вже встановлених пакетів; журнали інсталяції збережено. Windows VM або новий багатогігабайтний образ не створювалися.

| Перевірка | Результат | Межі |
| --- | --- | --- |
| `PATH=/usr/lib/llvm-21/bin:$PATH ./test.sh artifacts/v36-full-windows/boot-laurel_sprout.img` | 79 PASS; v36 image structural validation PASS | Частина тестів моделює ADB/failures, а не звертається до телефона; жодного `--boot` |
| Existing firmware C harnesses у suite | GCC/Clang ASAN+UBSAN, ARM64 QEMU PASS; allocation/read/USB/PMIC/menu/cleanup failures | Mock MMIO/SPMI не перевіряє електричні режими, реальні IRQ/DMA |
| `drivers/LaurelTouch/test-report.py` | GCC/Clang sanitizers + AArch64 QEMU, по 200000 mutations, PASS | Decoder, не Windows transport або KMDF |
| `test-report-cache.py` | До: UBSan signed shift; після: три compiler/ISA шляхи PASS | Справжня C-функція зі scalar/time-service stubs, не kernel runtime |
| `test-hid-caps.py` | До: maximum 2/report10; після PASS | Descriptor contract, не сертифікація HID/HLK |
| `research/verify-irq-variants.py` | Baseline, UFS-only, USB-only: 0 ASL errors/warnings; checksum/resource flags/ізоляція PASS | Компіляція не визначає правильний фізичний trigger |
| Existing ACPICA `_STA` / `_CLS` tests | PASS для simulated NVS | Не відтворюють, коли Acpi.sys викликає метод на телефоні |
| ARM64 PE build WinPE diagnostic | 14848 bytes, machine=0xAA64; SHA256 `aa3dc9d1a6834a3511f2594c0169d92fef54fbfd62fa68d044020e9a60100eb2` | Лінкування PE, не виконання Win32 API на телефоні |
| Applied NTFS/SYSTEM/INF/SYS + BCD/GPT checks | PASS, лише читання | Не новий physical readback після BSOD |
| `git diff --check` | PASS | Не апаратний тест |

Команди для нових перевірок з кореня:

```sh
PATH=/usr/lib/llvm-21/bin:$PATH python3 drivers/LaurelTouch/test-report-cache.py
python3 drivers/LaurelTouch/test-hid-caps.py
python3 research/verify-irq-variants.py
```

Логи before/after і результати — `logs/research-audit-2026-10-29/`. Повна firmware не перебудовувалася, бо її production-код не змінено; повний KMDF SYS не будувався за відсутності Windows WDK/MSVC. QEMU system/віртуальна Windows не моделювалися: типовий virt board не відтворює Mi A3 PHY, secure firmware, PMI632, GIC wiring чи SMMU. Повторювати однаковий VM boot замість отримання v37 не додає потрібного доказу.

## 10. Мінімальний план і один найбільш корисний наступний тест

**Наступний фізичний тест — один запуск уже встановленої v37 на незміненій v36**, без попереднього `Enable USB keyboard in menu`, з фотографією фінального storage inventory та disk probe. Нового запису firmware/Windows для нього не потрібно. У межах цього аудиту його не запускали.

Потрібно зафіксувати: `ACPI\PRP0001`, Hardware/Compatible IDs, `service`, `started`, `problem`, стан wpeinit; SCSI/storage children; geometry та read-only PASS/error для всіх знайдених PhysicalDrive. Якщо зависне — останній маркер перед зависанням і час очікування. Лог на `X:` тимчасовий, після reboot зникне; фото критичних рядків достатнє для першого розгалуження. Це практичний тест без залежності від ще непрацюючої USB-клавіатури.

| Результат v37 | Наступна мінімальна дія |
| --- | --- |
| UFS ACPI node відсутній після завершення wpeinit | Додати read-only фазовий NVS/HCS/HCE snapshot; перевірити `_STA`, а не міняти storage INF |
| Node є, немає `ACPI\CC_010901` / service | Перевірити фактичний `_CLS`/ID formation/DriverDatabase selection; змінювати лише matching contract |
| `storufs`, Code10 або немає LUN | Отримати problem NTSTATUS/HCI snapshot; UFS-only IRQ Level A/B є першим підготовленим resource experiment; окремо vendor init/DMA |
| Диски читаються, але потрібний GPT/NTFS не ідентифікований | Розширити лише read-only layout/target-partition probe |
| Саме target GPT `win` і NTFS читаються native | Пріоритет boot-device identity/раннього boot-start timing та різниці версій драйвера; не перепрошивати PHY навмання |
| wpeinit ще running або probe завис | Результат неповний; виправити спостережуваність/deadline, не оголошувати відсутність контролера |

Порядок патчів після цього: (а) лише потрібна діагностика або UFS IRQ; (б) readiness/identity тільки відповідно до результату; (в) USB enumeration/IRQ окремо; (г) GENI/GPIO + touch. Для кожного кроку фіксувати firmware SHA, BCD entry, ОС/driver version, чистий/теплий boot, конфігурацію хаба і результат. Відкат експерименту IRQ — повернення попередньої firmware; GPT/NTFS для цього не змінюються.

Storage acceptance: native driver реально started, потрібний LUN/4Kn/GPT/NTFS стабільно читається, встановлена ОС проходить 0x7B і повторний boot; окремо контрольована перевірка запису/flush після дозволу. Input acceptance: стабільні реальні keyboard events через LS hub/direct adapter та після Windows handoff. Один read PASS або живлення хаба цих критеріїв не замінюють.

## 11. Першоджерела, закріплення та відкриті питання

Важливі вихідні файли downstream збережені з SHA256 та exact URL у `primary-kernel/provenance.json`: `kernel/irq/proc.c`, `irqdomain.c`, `include/linux/irq.h`, `drivers/irqchip/irq-gic-v3.c`, `drivers/scsi/ufs/{ufs-qcom.c,ufs-qcom.h,ufshcd.c,ufshcd-pltfrm.c}`. Вони взяті з [точного Mi A3 kernel commit](https://github.com/selurvedu/msm-4.14_kernel_xiaomi_laurel_sprout/tree/d3766fc8cda2d96de2850faa9ce58e5a37ea9f9c). Офіційна Xiaomi гілка для звірки — [MiCode laurel-r-oss](https://github.com/MiCode/Xiaomi_Kernel_OpenSource/tree/laurel-r-oss); її наявність не доводить, що recovery зібрано з її HEAD. Тому аналіз `/proc` спирається на закріплений exact downstream, а не довільне новіше дерево.

Upstream SM6125 DT і QMP UFS PHY v6.17 збережені в `primary-upstream/`; API повернув commit `e5f0a698b34ed76002dc5cff3804a61c80233a7a`, Git blob IDs та SHA256 записані у provenance. Перше пряме завантаження raw отримало HTTP429; файли отримано через GitHub API без зміни ревізії. Недоступні wiki-сторінки не вважалися прочитаними.

Додатково переглянуто:

- [Renegade edk2-msm](https://github.com/edk2-porting/edk2-msm) та [Renegade FAQ](https://renegade-project.tech/en/faq); старий [офіційний docs repository](https://github.com/edk2-porting/renegade-project.org) архівний, його `en/edk2/port.md` — obsolete SDM845 guide, не готова інструкція SM6125.
- [Renegade Windows logging](https://github.com/edk2-porting/renegade-project.org/blob/master/en/windows/logging.md): WPP/ETL потребує відповідних provider/TMF для конкретних binaries, а не випадкових файлів від іншого BSP.
- [Renegade touch](https://github.com/edk2-porting/renegade-project.org/blob/master/en/windows/touch.md): приклад іншого сенсора/телефона і його power/bus dependencies; не рецепт FT3518.
- [SimpleInit upstream](https://github.com/BigfootACA/simple-init) плюс фактично використаний локальний fork `5e7e2a6…`: графічне меню не забезпечує Windows controller drivers.
- [Mu-Qcom](https://github.com/Robotix22/Mu-Qcom), локально закріплений `da65a559…`, `Status.md`, ginkgo DSDT; [WOA-Drivers](https://github.com/edk2-porting/WOA-Drivers), локальна ревізія `5243463…`, definitions/INF. Сумісність оцінювалася за IP/resources, не за загальним branding.
- [Microsoft ACPI tables](https://learn.microsoft.com/en-us/windows-hardware/drivers/bringup/acpi-system-description-tables) та [Windows UEFI requirements](https://learn.microsoft.com/en-us/windows-hardware/drivers/bringup/uefi-requirements-that-apply-to-all-windows-platforms): загальні контракти не замінюють перевірки конкретної реалізації.

Невирішені питання на момент первісного аудиту: фактичний результат v37; Compatible ID та problem NTSTATUS UFS; GIC interrupt configuration; vendor HCI revision та поведінка після reset; SMMU stream/translation/fault і DMA buffers; native LUN geometry; повний UEFI→ACPI boot path; стабільність LS клавіатури без цього хаба; GENI/TLMM Windows transport; точні runtime firmware/board IDs Wi-Fi/BT/audio. Статус: **UEFI + Linux probe + WinPE працюють; повна Windows встановлена, native storage/input ще не працездатні**.

## 12. Фізичний результат v37 і наступний ізольований тест

Після завершення дослідження власник знову надав телефон у Fastboot та дозволив продовжити фізичні тести. Перевірено exact serial/product, unlocked, slot b, boot partition sizes та battery-soc-ok=yes. Телефон перезапущено без запису прошивки; власник відкрив Windows Boot Manager/WinPE без native USB stack. Усі три оригінальні фото збережені без обробки: `logs/photos/v37-final-storage.jpg`, `v37-inventory.jpg`, `v37-overview.jpg`; їх хеші та транскрипція ключових полів — `logs/attended-v37-storage-20261029.json`.

Факти: Windows PE 19041.1, ARM64, 8 CPU, RAM3042 MiB; UFS ACPI instance `ACPI\PRP0001\0`, started=0, problem=28, service не виведена; wpeinit exited code=0. Compatible IDs включають `ACPI\CLS_0001&SUBCLS_0009&PI_01`, але в показаному списку немає `ACPI\CC_010901` або `PCI\CC_010901`. Видимі PhysicalDrive2..7 дають error=2; початок дискового списку 0..1 не повністю потрапив у фото. SCSI/storage дітей не показано. Це підтверджує enumeration і достатній `_STA` у цьому boot, але не запуск HCI мініпорта.

Code28 позначає відсутність установленого/вибраного драйвера; точний problem NTSTATUS не виводиться. Невідповідність фактичних IDs обом generic Models конкретного INF — окремий виміряний дефект matching. [Microsoft Code28](https://learn.microsoft.com/en-us/windows-hardware/drivers/install/cm-prob-failed-install). Попереднє припущення про автоматичне формування `ACPI\CC_010901` лише з `_CLS` було помилковим. Наявність correct Start/INF/DriverDatabase не допомагає без сумісного device ID.

**v38:** зберегти `_HID=PRP0001`, `_UID`, `_CLS`, NVS gate, IRQ, MMIO, clocks та образи Windows; додати лише `Name (_CID, "PCI\\CC_010901")` для generic `UfsInstall`. ACPI 6.4 §6.1.2 прямо дозволяє у `_CID` bus-specific PCI class ID, зокрема формат `PCI\CC_ccsspp`. Обидві перевірені версії inbox INF використовують однакову generic install section для PCI та ACPI class IDs. Це не перейменування SoC на 8996 і не застосування його vendor FeatureFlags.

Host acceptance: реальний AML містить точний CID із одним зворотним слешем; ACPICA виконує `_CID`, `_CLS`, `_STA`; MMIO/IRQ байти збережені; обидва native-UFS AML тести PASS. Наявність правильного рядка в AML ще **не доводить**, що Acpi.sys поверне bus-specific CID без перетворення; це головна вимірювана умова нового фізичного тесту.

Physical acceptance v38: спочатку Compatible IDs та `service=storufs`, потім started/problem і PhysicalDrive read. Якщо CID не повернувся у форматі INF — драйвер не звинувачувати, перевіряти Windows-compatible bridge INF/дозволений ID шлях. Якщо service з'явилася, але Code10/немає LUN/зависання — перейти до IRQ/HCI/vendor-init/DMA, не вважати всю причину 0x7B вже усуненою. WIM, BCD, GPT та повна Windows для цього тесту не переписуються.

На новому ПК старі BaseTools `.d` посилалися на відсутні GCC16 headers. Щоб не чистити старі невідстежувані файли, створено малий окремий source snapshot BaseTools і pinned Brotli через git archive. `edk2-msm/build.sh` тепер використовує стандартний `EDK_TOOLS_PATH` і для make, як уже робить edksetup. Це host build fix; firmware resource зміна лишається тільки `_CID`. Відсутні build dependencies встановлені з офіційних Ubuntu пакетів; невдалі спроби збірки також збережені в окремих логах.

v38 повністю зібрана для ARM64; 79 host-тестів, ACPICA, memory map, Android boot image та compiled ACPI resource checks PASS. Image SHA256 `074ef0444fa6a7c01cca08bc5286317c8f37fcdea89d81805c7b9261e3226720`, DSDT667 bytes. Після перевірки backup manifest та Fastboot identity образ записано тільки в boot_b і прийнято команду reboot. Журнал `logs/v38-hardware-flash.json` фіксує TRANSFER_ONLY; `logs/attended-v38-storage-20261029.json` — AWAITING_OBSERVATION. Фізичний запуск і прийняття CID Windows поки не підтверджені. Попередні v36 образи та31 старий Brotli dependency file не видалені.

## 13. Фізичний результат v38 та ізольований IRQ тест v39

Оригінальні фото збережені як `logs/photos/v38-final-storage.jpg` та `v38-inventory.jpg`, SHA256 — у `logs/attended-v38-storage-20261029.json`. WinPE показує `ACPI\PRP0001\0`, **service=storufs**, started=0, **problem=10**; у Compatible IDs присутній **PCI\CC_010901**. wpeinit exited0. Видимі PhysicalDrive2..7 недоступні з error2; перші0..1 не повністю потрапили у фото. Отже, bus-specific CID прийнято і generic binding фізично підтверджено. Попередній статус AWAITING для v38 у розділі12 історичний; action/build журнали оновлені фактичним результатом.

Code10 означає відмову start-device у driver stack, а не відсутність matching driver. Він не визначає, чи відмова сталася до HCI reset, на IRQ, link startup або DMA. Потрібний точніший NTSTATUS — **DEVPKEY_Device_ProblemStatus**; поточна v37 WinPE-програма його не читає. [Microsoft Code10](https://learn.microsoft.com/en-us/windows-hardware/drivers/install/cm-prob-failed-start), [ProblemStatus property](https://learn.microsoft.com/en-us/windows-hardware/drivers/install/devpkey-device-problemstatus).

**v39 — одна фізична змінна:** UFS GSIV388 Edge→Level, ActiveHigh/Exclusive незмінні; USB залишається Edge/High/Shared. CID, `_STA`, `_CLS`, MMIO, clocks, SMMU policy, Windows, WIM та BCD збережені. Це перевірка ранжованої IRQ гіпотези з розділів4-5; якщо Code10 не зникне, не можна оголошувати IRQ доведеною причиною або випробовувати довільні vendor flags без нових даних.

Реальний ARM64 build пройшов інкрементально за10с, з тим самим workspace, інструментами та FIRMWARE_VER, що v38. Збережені v38 boot image/raw FD не перезаписані; перед використанням його build cache окремо зафіксовані DSDT source і всі чотири pure ACPI tables. `artifacts/v39-ufs-level-irq/v38-v39-acpi-comparison.json` підтверджує: DSDT667 bytes змінився тільки у flags byte offset184 (3→1) та checksum offset9 (134→136); GTDT/APIC/FACP побайтно однакові. Новий image SHA256 `b875b0b15511a7dd0ec08f9b103d5464d9dc2ba2733d9aa969f1ff8f46f352f8`.

79 host-тестів, AML CID/CLS/STA/resource checks та структурна перевірка boot image PASS. `validate-acpi.py` тепер перевіряє повний UFS interrupt descriptor і CID, а не лише наявність числа388. Дослідницький `verify-irq-variants.py` підтримує зворотний Edge control у тимчасовому дереві, якщо Level уже застосовано. Тести не визначають електричний режим чи Windows interrupt delivery.

Після повторної перевірки enrollment/slot/battery та backup manifest записано тільки boot_b; Fastboot write/reboot прийняті. Журнали: `logs/v39-hardware-flash.json`, `logs/attended-v39-storage-20261029.json`; **фізичний результат v39 очікується**. Якщо Code10 збережеться, наступне інформативне доповнення — ProblemStatus NTSTATUS і деталі ресурсів/драйвера, до нових апаратних змін.

## 14. v39: Code10 залишився; v40: точніша діагностика

Фото `logs/photos/v39-final-storage.jpg`, `v39-inventory.jpg` підтвердили started0/problem10/service=storufs, сумісний PCI class ID, wpeinit exited0 та недоступні видимі PhysicalDrive. Їх SHA256 і ключові поля збережено в `logs/attended-v39-storage-20261029.json`; build record v39 оновлений. IRQ-only Level зміна не усунула start failure. Це не доводить правильності Edge, не відкидає всіх IRQ проблем і не визначає іншу причину.

v40 не змінює hardware resources, драйвер StorUFS, kernel чи boot manager. В `tools/WinPE/usb-diag.c` додано динамічний виклик `CM_Get_DevNode_PropertyW` для read-only `DEVPKEY_Device_ProblemStatus` (WDK Devpkey.h GUID4340a6c5-93fa-4706-972c-7b648008a5a7, PID12). Значення друкується як8 hex цифр лише при CR_SUCCESS, DEVPROP_TYPE_NTSTATUS та розмірі4. Відсутність API/property, неправильний тип/розмір друкуються окремо як unavailable. Нуль означає відсутність додаткового контексту, а не успішний start. [Microsoft property contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/install/devpkey-device-problemstatus), [CM API](https://learn.microsoft.com/en-us/windows/win32/api/cfgmgr32/nf-cfgmgr32-cm_get_devnode_propertyw).

Нова перевірка компілює саме production reporter з керованими відповідями API: exact NTSTATUS, zero context, missing API/property, wrong type, короткий/завеликий розмір. GCC/Clang ASAN+UBSAN та AArch64 QEMU PASS; усього **80 host-тестів PASS**, лог `logs/v40-host-suite.txt`. Це перевірка логіки з test doubles, не Windows Configuration Manager runtime. Реальний ARM64 PE також зібраний; exe SHA256 `f635a8a629fad69dd1e888d259396288951698d2f62473c46be0d72f5248ddf0`. У WIM додано тільки власну програму/наявний startup script поверх перевіреної v37 бази. WIM integrity verification PASS.

Для встановлення повернуто original boot_b і recovery. ADB/root/serial/slot перевірені; повні хеші обох boot images збіглися з backup manifest. GPT primary metadata та BCD перевірено до й після WIM update: без змін. Старий WIM збережено як `sources/boot.wim.pre-v40-ntstatus`; новий210116517 bytes, SHA256 `797011c79ee70fa0783a67a0b696a2e98d34e72eedafed885105ff503f08ade7`, збіг після unmount/remount. Повна Windows і її розмітка не записувалися.

Потім повернуто точний v39 boot image SHA256 `b875b0b15511a7dd0ec08f9b103d5464d9dc2ba2733d9aa969f1ff8f46f352f8` у boot_b і прийнято reboot. Журнали: `logs/v40-recovery-readback.json`, `v40-pre-update-identities.json`, `v40-winpe-storage-update.json`, `v40-post-update-identities.json`, `v40-firmware-v39-flash.json`, `attended-v40-storage-20261029.json`. PC media/source/test manifests — `artifacts/v40-ufs-status/`. **v40 — WinPE update на firmware v39; фізичний рядок ProblemStatus ще очікується.** Наступну апаратну зміну обирати за цим результатом, не за самим Code10.

## 15. v40: конкретний NTSTATUS, виконання справжнього StorUFS/Storport та v41

### Фізичний результат і межа висновку

Фото `logs/photos/v40-problem-status.jpg` підтверджує **ProblemStatus=0xC0000182**, started0/problem10/service=storufs; wpeinit exited0, видимі диски недоступні з error2. SHA256 фото `63f8dfeff41d991e90ce69c93592ba2cc32326c0228dd97e888d933d0373c51e`; спостереження внесене в `logs/attended-v40-storage-20261029.json` і build record v40. Microsoft визначає цей код як **STATUS_DEVICE_CONFIGURATION_ERROR**. Це конфігураційна відмова запуску, але сам код не визначає її внутрішню гілку. [MS-ERREF, NTSTATUS values](https://learn.microsoft.com/en-us/openspecs/windows_protocols/ms-erref/596a1078-e883-4972-9bbc-49e60bebca55).

За уточненням власника головна мета залишається **повним Windows-портом**. Linux розглядається лише як допоміжний стенд; окремий повний дистрибутив на телефон не встановлювався. Перезаписувати встановлену Windows для усунення цього start failure зараз немає підстав.

### Точні бінарні версії та відтворення

Досліджено **наявні** Microsoft ARM64 drivers з перевірених образів, а не випадкові driver packs:

| Компонент | Версія / SHA256 | Адреса аналізованої функції |
| --- | --- | --- |
| WinPE StorUFS | 10.0.19041.1, `93b7c0df46f569bf76d9c7ee57e59e20f508a82227f7b4d34433fbf674c977b1` | UfsFindAdapter VA1C00018B0; UfsGetRegisterAddress VA1C0008D48 |
| Installed StorUFS | 10.0.19041.3636, `575b0e8d93a7787871418830693d59e1c997de840ac00f208722ea22bfbc0472` | UfsGetRegisterAddress VA1C000A468 |
| Той самий WinPE Storport | `57cd4071829cdc625e52580c47d43bb0ae770702800f7974f651d2843fa2b5f4` | RaCallMiniportFindAdapter VA1C0014910 |

Public PDB завантажено лише з [Microsoft Symbol Server](https://learn.microsoft.com/en-us/windows/win32/debug/using-symsrv). Посилання, GUID, hashes, disassembly та symbol maps збережені в `logs/v40-storufs-analysis/` і `native/`. WinPE StorUFS/Storport PDB мають той самий GUID і відповідні section RVAs, але stripped PDB Age3 проти PE CodeView Age1; це записано як обмеження provenance. Імена функцій corroborated actual callback pointers/section offsets. Висновки виконання нижче залежать від SHA-перевірених **байтів SYS**, а не виконання PDB. Не заявляється точне private source/line mapping.

`python3 research/replay-storufs-mmio.py` відображає обидва незмінені PE code images у тимчасовому Linux ARM64 user process під QEMU. Тільки викликаний import StorPortGetDeviceBase замінений контрольованим stub; для повного WinPE UfsFindAdapter також stub registry lookup повертає non-success, щоб зберегти реальні default settings. Прогін показав:

- ACPIBus17, flags0, початковий BAR0, реальний board range0x04804000/0x3000: **жодного map call**, register pointerNULL.
- Той самий input із bit30: map першого range через PNPISABus15; це перевірка механізму, **не схвалення прапора**.
- PCI control з відомим правильним BAR: map без bit30; mismatch BAR і zero range count не створюють map; відмова map API залишає NULL.
- **Повний справжній UfsFindAdapter WinPE**, synthetic ACPI/default-registry input: повертає **SP_RETURN_BAD_CONFIG=3**, не намагаючись map MMIO або запускати HCI.

З машинного коду: DriverEntry оголошує AdapterInterfaceType17. UfsFindAdapter заповнює target BAR field (+0xDA0 device extension) через PCI config лише для PCI5 або через dump context. UfsRegistryReadControllerSettings ініціалізує FeatureFlags (+0xDC4) нулем. UfsGetRegisterAddress без special flags шукає range зі start address, рівною target BAR; це не вибір першого ACPI memory range. Після його повернення NULL негайно перетворюється на SP_RETURN_BAD_CONFIG. Generic INF не встановлює FeatureFlags; `UfsQualcomm8996Install.HW.AddReg` встановлює0x40000000.

Окремий `python3 research/replay-storport-status.py` виконує справжній RaCallMiniportFindAdapter, підставляючи контрольований miniport callback і CFG branch trampoline. **Return3 фізично відтворений кодом Storport як0xC0000182**; controls return0→C0000225, return1→00000000, return2→C00000C2, return4→C00000E5 також PASS. Це підтверджує причинний зв'язок двох software-гілок. Логи: `mmio-replay-both.txt`, `storport-status-replay.txt`. Підготовлені kernel images не інсталювалися/не змінювалися; Microsoft machine code не вбудовано в research scripts.

**Межа:** QEMU user не є моделлю UFS/PHY/IRQ/SMMU Mi A3 і не є Windows kernel VM. Потрібне ще live підтвердження assigned resources і registry settings; actual miniport ConfigInfo/extension не зчитані з телефона. Код0xC0000182 може походити й з інших configuration checks; це сильна відтворена гіпотеза, а не оголошення завершеного root cause. [WDK HwStorFindAdapter](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/storport/nc-storport-hw_find_adapter), [StorPortGetDeviceBase contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/storport/nf-storport-storportgetdevicebase).

### Чому не застосовано QCOM24A5 / FeatureFlags bit30

Цей прапор змінює не лише mapping: UfsStartAdapter викликає Qualcomm pre-link/clock configuration. Після успішного link stage є запис через StorPortWriteRegisterUlong у **HCI base+0x3744** (WinPE VA1C000403C..4048; installed VA1C0005390..539C). Наша exact HCI resource —0x04804000/0x3000; target0x04807744 лежить за цим вікном і в окремій області PHY, що починається0x04807000. Установлений новіший SYS має той самий vendor access.

Звідси випливає конкретна несумісність із нашим **поточним ресурсним контрактом**. Вона не доводить фізичне призначення всіх8996 регістрів або будь-яку сумісність SM6125. Без перевірки exact vendor ABI не слід міняти HID на QCOM24A5, вмикати bit30 чи розширювати CRS навмання. У вихідному коді точного Mi A3 kernel HSSeriesB узгоджується зі значенням2, але це не перевіряє інші vendor writes. Вивчений WOA-Drivers revision не містить окремого UFS пакета в definitions/tree names; Mu-Qcom інших Xiaomi використовує QCOM24A5, що саме по собі не переносить їх hardware contract на Mi A3.

### Оновлене ранжування та мінімальні зміни

| Гіпотеза | Поточні докази | Що розділить варіанти |
| --- | --- | --- |
| **1. ACPI MMIO selection у generic StorUFS** | Обидва exact SYS відтворюють no-map; повний WinPE FindAdapter→return3; exact Storport→observed C0000182 | v41: призначений memory range, selected INF section, live FeatureFlags; пізніше kernel trace ConfigInfo/map result |
| **2. Інша рання PnP/resource конфігурація** | Status належить цій категорії; actual ConfigInfo не захоплений | allocated/boot descriptors, тип/діапазон memory, IRQ, selected registry branch |
| **3. Qualcomm init/PHY/clocks/reset** | Generic native reset/link ще не пройдені; inherited UEFI success недостатній | Лише після успішного map — HCI/start trace без неперевірених vendor writes |
| **4. IRQ/DMA/SMMU** | v39 UFS Level не усунув Code10; mapping failure у replay передує їм | Після старту/черг — interrupts/fault evidence, DMA addresses/coherency |
| **5. GPT/4Kn/NTFS/boot identity** | SHA всього тому й identities збігалися; зараз немає навіть PhysicalDrive | Native LUN read і read-only GPT/target NTFS identification; далі boot path |

Мінімальна **семантика** виправлення mapping, якщо live input підтвердиться: окремий non-PCI ACPI шлях вибирає валідний призначений memory range, зберігає правильні bus translation/length, обробляє NULL map і cleanup; **vendor flags залишаються0**. PCI/dump та інші vendor paths зберігаються. Це вимога до Windows storage implementation, а не чергова AML підміна. UEFI non-discoverable PCI façade не створює native PCI configuration space для Windows.

У наявного signed inbox SYS немає перевіреного окремого registry switch саме для цієї семантики. Потрібен перевірений підтримуваний драйвер або власний/source-available miniport із board adaptation, ARM64 WDK build і контрольованим test signing. Не підмінено його незавершеним pseudo-driver, не патчено/не розгорнуто Microsoft SYS. Готова звичайна firmware build цього дефекту Windows-коду не виправляє. USB/HID, GENI/TLMM touch, graphics/power та інші підсистеми й далі потребують незалежних контрактів із розділів6–7; успіх storage не означатиме «все працює».

### v41 — один найінформативніший наступний тест

До того самого діагностичного застосунку додано: CM_DRP_LEGACYBUSTYPE; **ALLOC_LOG_CONF і BOOT_LOG_CONF** memory/IRQ descriptors; hardware-key FeatureFlags/HSSeries; selected driver InfPath/InfSection/DriverVersion; service Parameters/Device overrides. Відсутні/невірного типу значення друкуються явно, не як zero. CM descriptors і devnode bus property явно позначені як **не live Storport ConfigInfo**. IRQ number/flags не називаються kernel-translated vector, API його тут не надає.

Усі registry opens — KEY_QUERY_VALUE та RegDisposition_OpenExisting або RegOpenKeyEx(read). Resource APIs лише читають, а CM_Free_Res_Des_Handle / CM_Free_Log_Conf_Handle звільняють **handles**, не системні ресурси. Enumeration обмежена32 handles, byte buffers перевіряються до декодування; registry strings перевіряють type/size/termination. Невідомі/короткі descriptors позначаються undecoded. Код не вмикає прапорів, не reset-ить UFS, не записує raw disks; його лог лишається на volatileX:.

`test_winpe_storage_config.py` виконує production readers з injected API failure, oversize/short descriptors, invalid registry type/size/termination, missing values, cap32 і перевіркою handle cleanup/read-only access. GCC15 і Clang21 ASAN+UBSAN та AArch64 QEMU PASS. Повний suite — **81PASS**, `logs/v41-host-suite.txt`; cross-compiled ARM64 PE і WIM integrity PASS. Ці тести не перевіряють реальне CM/registry середовище Windows. WIM SHA256 `cbb9fcc8a8f70eb8d26ba0c9d0163cc0f23e57260c80ff3c72316ad1c3b17463`, exe SHA256 `79ce8a0268c3b907aa1787db63149cf762196e226f5eec78c2f6a145422579b6`; metadata в `artifacts/v41-ufs-resources/media-manifest.json`.

Телефон перевірений у Fastboot, original boot_b відновлено через serial-bound guard; reboot recovery прийнятий. Журнали `logs/v41-recovery-boot-restore.json`, `v41-recovery-reboot.json`. **Доступ ADB, встановлення v41 і фізичний результат очікуються.** Після доступу — readback boot hashes/GPT/BCD, guarded заміна лише WIM зі збереженням v40, remount readback; повернути exact firmware v39. Наступне фото має показати `[UFS CONFIG V41]` цілком. Без цих даних vendor register experiments не запускаються.

Першоджерела API: [CM_Get_First_Log_Conf](https://learn.microsoft.com/en-us/windows/win32/api/cfgmgr32/nf-cfgmgr32-cm_get_first_log_conf), [CM_Get_Next_Res_Des](https://learn.microsoft.com/en-us/windows/win32/api/cfgmgr32/nf-cfgmgr32-cm_get_next_res_des), [CM_Open_DevNode_Key](https://learn.microsoft.com/en-us/windows/win32/api/cfgmgr32/nf-cfgmgr32-cm_open_devnode_key). Exact kernel/upstream commits і функції залишаються в розділах4–7 та їх provenance manifests.

## 16. v41: установлено й перевірено, фізичні дані очікуються

Після підтвердження власника ADB працює в recovery. Serial/product/root і slotb перевірені; повні SHA256 boot_a та original boot_b збіглися з `backups/manifest.json`. Усі source hashes підготовленого build record v41 також збіглися. GPT protective MBR/header/entries відповідають enrolled backup; BCD SHA256 лишився `eac747dd654411c9bc20d2156dec92c1c9a594500232e35fb2c6534fac8c163f`. Поточний WIM до оновлення відповідав v40; на ESP було2936832000 вільних байтів.

Через `deploy-winpe-usb-update.py` встановлено тільки новий `sources/boot.wim`:211066957 bytes, SHA256 `cbb9fcc8a8f70eb8d26ba0c9d0163cc0f23e57260c80ff3c72316ad1c3b17463`. Кожен RAM-staged chunk перевірявся; повний staged hash збігся до activation. v40 збережено як `sources/boot.wim.pre-v41-resources`. Після unmount/remount read-only обидва hashes збіглися; журнал має стан **INSTALLED_AND_READBACK_VERIFIED**. Повторна перевірка GPT/BCD підтвердила відсутність змін. Повний `win` не записувався і повторно не копіювався.

Після reboot bootloader serial/product/slot/partition sizes/unlocked/battery guard перевірені штатним flasher. Повернуто **той самий firmware v39**, boot image SHA256 `b875b0b15511a7dd0ec08f9b103d5464d9dc2ba2733d9aa969f1ff8f46f352f8`, тільки в boot_b; команда reboot прийнята. Після цього boot_b знову містить експериментальну UEFI, а не original recovery; original readback вище стосується контрольної точки до повернення firmware. Успішний Fastboot write/reboot не є доказом виконання нового WinPE.

Журнали: `logs/v41-recovery-readback.json`, `v41-pre-update-identities.json`, `v41-winpe-storage-update.json`, `v41-post-update-identities.json`, `v41-firmware-v39-flash.json`, `attended-v41-storage-20261029.json`. Build record v41 оновлено. Нових змін C/AML після підготовленого й перевіреного WIM немає; повторення всього host suite лише через deployment не потрібне.

Для storage-only спостереження власникові запропоновано **Windows Boot Manager без + USB**, звичайний кабель ПК та WinPE у BCD. Це запускає ту саму Windows-діагностику без експериментальної USB host preparation. Потрібен блок `[UFS CONFIG V41]`: LegacyBusType; allocated/boot memory base/end/IRQ; hardware FeatureFlags; selected InfSection. **Фізичний результат ще не отримано**, жодна нова native storage/input сумісність не заявляється.

## 17. Фізичний результат v41 і зупинка за запитом власника

Фото збережено без зміни в `logs/photos/v41-ufs-config.jpg`; hash і транскрипція — `logs/attended-v41-storage-20261029.json`. Воно підтверджує:

- UFS `ACPI\PRP0001\0`: started0/problem10/service=storufs, ProblemStatusC0000182.
- LegacyBusType17; allocated configuration недоступна, CM14. Boot configuration присутня: memory0x04804000..0x04806FFF, IRQ388; enumeration CM15 є завершенням списку.
- Hardware-key FeatureFlags та HSSeries відсутні (error2), це **не прочитане значення0**. Обрано storufs.inf / UfsInstall, DriverVersion10.0.19041.1; service Parameters/Device також недоступний з error2.
- Storage candidate/controller/SCSI/volume nodes=1, wpeinit exited0. Рядків PhysicalDrive на цьому фото немає; їх результат не домислюється.

Це підтверджує на телефоні важливі входи PC replay: ACPI bus, ненульова правильна boot MMIO-адреса, generic install section без vendor setting. Воно посилює висновок про mapping blocker із розділу15. Водночас CM boot descriptors не є live miniport ConfigInfo, extension або трасою виклику map API; точна гілка виконання телефона ще не зафіксована. Відсутня allocated configuration після failed start сама по собі не встановлює дефект ACPI.

Наступний обґрунтований напрям — ізольоване виправлення ACPI MMIO selection без8996 vendor operations, з перевіркою actual adapter configuration і signing/build contract. Нового driver patch, BCD/testsigning зміни чи hardware experiment після цього фото **не виконано**.

Власник попросив закінчувати. Роботу зупинено; збережено лише фото, спостереження та документи на ПК. Телефон не перезавантажувався/не відновлювався/не вимикався на цьому кроці; останній фізично підтверджений стан — WinPE v41 на firmware v39, boot_b містить тестову UEFI. Наступний запуск роботи має починатися з перевірки фактичного режиму телефона.
