# GooseOS

<a href="https://github.com/UshakovSergeySergey/goose-os/actions/workflows/build.yml?query=branch%3Amain">
  <img src="https://img.shields.io/github/actions/workflow/status/UshakovSergeySergey/goose-os/build.yml?branch=main&label=Build%20GooseOS&logo=github" alt="Build GooseOS" width="310">
</a>

*Read in English: [README.md](README.md) · Дорожная карта проекта: [ROADMAP.ru.md](docs/ROADMAP.ru.md) · Блог о разработке: [Трипл фолт](https://t.me/+nXGP9_HFbawxZDEy)*

![Обзор GooseOS](docs/preview.webp)

Учебное 64-битное ядро операционной системы на freestanding C++20 для архитектуры `x86_64`, использующее загрузчик **Limine** (`v12.11.1`, ревизия протокола `6`).

> **Примечание:** начиная с версии `GooseOS v0.4.0` базовая ревизия протокола Limine в `src/main.cpp` временно понижена с `6` до `4`, чтобы аппаратные прерывания от контроллера `8259 PIC`, таймера `PIT` и контроллера `PS/2` напрямую доходили до процессора. После реализации менеджера виртуальной памяти (`VMM`) и драйверов `Local APIC` / `IOAPIC` ядро перейдёт на `APIC` и вернётся к ревизии `6`.

## Цель проекта

Конечная цель GooseOS — запуск Quake III Arena со звуком и возможностью игры по локальной сети на двух реальных компьютерах под управлением GooseOS.

Промежуточные этапы — запуск Quake и Quake II.

Подробнее в [дорожной карте проекта](docs/ROADMAP.ru.md).

## Структура проекта

* `src/main.cpp` — точка входа в ядро (`kmain`), инициализация базовых подсистем (`GDT`, `PIC`, `IDT`, `PIT`, клавиатура `PS/2`) и запуск интерактивной оболочки.
* `src/arch/x86_64/cpu.hpp` / `cpu.cpp` — низкоуровневое управление ядром процессора (`cli`, `sti`, `hlt`, `pause`), перезагрузка системы и запрос информации о CPU через `CPUID` (`queryInfo`).
* `src/arch/x86_64/port.hpp` — типобезопасная работа с портами ввода-вывода x86 (`read<T>`, `write<T>`, `wait`).
* `src/arch/x86_64/descriptor_table.hpp` — структура-обёртка над указателем (размер и адрес) для передачи таблиц `GDT` и `IDT` в регистры процессора `GDTR` и `IDTR`.
* `src/arch/x86_64/gdt.hpp` / `gdt.cpp` / `gdt.S` — таблица глобальных дескрипторов (`GDT` с сегментами кода и данных для уровней привилегий `Ring 0` и `Ring 3`) и сегмент состояния задачи (`TSS`) с выделенным стеком `IST1` для `Double Fault`.
* `src/arch/x86_64/pic.hpp` / `pic.cpp` — драйвер контроллеров прерываний `Intel 8259 PIC`, перенаправляющий аппаратные линии `IRQ 0..15` на векторы прерываний `IDT 32..47`.
* `src/arch/x86_64/idt.hpp` / `idt.cpp` / `isr.S` — таблица дескрипторов прерываний на 256 векторов (`IDT`), ассемблерные заглушки `ISR` (`isrStub0..255`) и диспетчеризация прерываний и исключений.
* `src/arch/x86_64/pit.hpp` / `pit.cpp` — драйвер системного таймера `8253/8254 PIT` (`1000 Гц`); отслеживает время работы системы и реализует ожидание в миллисекундах (`sleepMilliseconds`).
* `src/arch/x86_64/linker.ld` — скрипт линковщика (Higher Half Kernel `0xffffffff80000000`, раскладка сегментов по страницам 4 КБ).
* `src/drivers/serial.hpp` / `serial.cpp` — драйвер последовательного порта UART 16550 (`COM1`) для ранних логов ядра и диагностики при панике ядра.
* `src/drivers/key_event.hpp` — структуры событий клавиатуры, кодов клавиш и флагов модификаторов.
* `src/drivers/keyboard.hpp` / `keyboard.cpp` — драйвер клавиатуры `8042 PS/2` (`IRQ 1`) с декодированием Scan Code Set 1, отслеживанием `Shift`/`CapsLock` и кольцевым буфером событий.
* `src/gfx/font8x16.hpp` — таблица растрового шрифта IBM VGA 8x16 для отрисовки символов во фреймбуфер.
* `src/gfx/console.hpp` / `console.cpp` — 32-битная текстовая консоль (XRGB) с прокруткой, поддержкой цветов и программным XOR-курсором (`Underline` / `Block`).
* `src/gfx/panic_screen.hpp` / `panic_screen.cpp` — графический экран `Kernel Panic` с полным дампом регистров процессора и ASCII-артом.
* `src/kernel/panic.hpp` / `panic.cpp` — обработчик критических ошибок ядра и необработанных исключений CPU с защитой от повторного Triple Fault и выводом в Serial и на экран.
* `src/kernel/shell.hpp` / `shell.cpp` — интерактивная командная оболочка (`goose> `) с редактированием строки, переносом длинных команд, автодополнением по `Tab`, горячими клавишами `Ctrl+L`/`Ctrl+C` и историей с сохранением черновика.
* `src/kernel/random.hpp` / `random.cpp` — быстрый генератор псевдослучайных чисел `Xorshift32` (`seedRandom`, `nextRandom`, `randomRange`) для подсистем ядра.
* `src/kernel/shell_commands.hpp` / `shell_commands.cpp` — встроенные команды оболочки (`help`, `clear`, `version`, `uptime`, `echo`, `honk`, `panic`, `reboot`, `shutdown`, `cpuid`, `newyear`).
* `src/kernel/new_year/scene.hpp` / `scene.cpp` — процедурный генератор новогодней пиксель-арт сцены и delta-рендерер изменённых клеток.
* `src/kernel/new_year/demo.hpp` / `demo.cpp` — интерактивная новогодняя демка (`newyear`) со снегопадом, ветром и салютами.
* `src/lib/char.hpp` — функции классификации ASCII-символов (`isSpace`, `isAlpha`, `isDigit`, `isWordChar`, `isPrintable`).
* `src/lib/ring_buffer.hpp` — шаблон кольцевого буфера фиксированной ёмкости.
* `src/lib/string.hpp` — функции сравнения строк, проверки префикса, обрезки пробелов и безопасного копирования.
* `src/lib/text_output.hpp` — CRTP-база статического полиморфизма для форматирования строк, десятичных и шестнадцатеричных чисел.
* `src/lib/log.hpp` / `log.cpp` — потоковый RAII-логгер (`Log::info()`, `ok()`, `warning()`, `error()`), дублирующий вывод в Serial и Console.
* `src/lib/traits.hpp` — базовые метафункции и концепты C++20 для freestanding-среды.
* `.github/workflows/build.yml` — GitHub Actions пайплайн для автоматической сборки `.iso` и публикации релизов.
* `assets/bootloader_wallpaper.jpg` — фоновое изображение с логотипом для меню загрузчика Limine.
* `limine.conf` — конфигурация и цветовая тема загрузчика Limine.
* `scripts/setup.sh` — скрипт загрузки и сборки SDK Limine в `third-party/limine`.
* `scripts/make-bootable-usb.sh` — скрипт побитовой записи образа `.iso` на USB-флешку.
* `CMakeLists.txt` — конфигурация кросс-компиляции (`x86_64-elf`) и упаковки загрузочного `.iso`.

## Зависимости (Ubuntu / Debian)

Для сборки и запуска потребуются:
* `clang`, `lld`, `cmake`
* `xorriso` (для создания гибридного ISO-образа)
* `qemu-system-x86` (для запуска в виртуальной машине)
* `curl`, `tar`, `make`, `gcc` (для первичной настройки Limine)

```bash
sudo apt update && sudo apt install -y clang lld cmake xorriso qemu-system-x86 curl tar make gcc
```

## Первичная настройка и сборка

1. **Скачать и подготовить загрузчик Limine** (выполняется один раз после клонирования):
   ```bash
   ./scripts/setup.sh
   ```

2. **Сконфигурировать сборку CMake** (выполняется один раз или после изменения `CMakeLists.txt`):
   ```bash
   cmake -B build
   ```

3. **Собрать образ и запустить в QEMU** (вывод Serial-порта перенаправлен в `stdio`):
   ```bash
   cmake --build build --target run
   ```

## Цели сборки (CMake Targets)

| Команда | Описание |
| :--- | :--- |
| `cmake --build build` | Цель по умолчанию (`all`): компилирует ядро и собирает `build/goose-os.iso`. |
| `cmake --build build --target kernel.elf` | Компилирует и линкует только исполняемый бинарник ядра `build/kernel.elf`. |
| `cmake --build build --target iso` | Собирает гибридный загрузочный образ `build/goose-os.iso` (BIOS + UEFI). |
| `cmake --build build --target run` | Собирает актуальный `.iso` и запускает его в эмуляторе QEMU. |
| `cmake --build build --target clean` | Очищает скомпилированные объектные файлы и бинарник ядра. |

## Запись на USB-флешку

Для создания загрузочной флешки (режим побитовой записи `dd` для BIOS и UEFI):

1. Определите имя устройства вашей флешки (например, `/dev/sdb`):
   ```bash
   lsblk -o NAME,SIZE,MODEL,TRAN
   ```

2. Запишите собранный образ с помощью скрипта (все данные на флешке будут удалены):
   ```bash
   sudo ./scripts/make-bootable-usb.sh build/goose-os.iso /dev/sdX
   ```

> **Примечание:** для запуска на реальном ПК в настройках UEFI необходимо отключить **Secure Boot**.

## Участие в разработке

GooseOS — личный учебный и инженерный проект. На данном этапе сторонние Pull Request не принимаются.

При этом я открыт к техническим обсуждениям, замечаниям, сообщениям об ошибках и предложениям.
