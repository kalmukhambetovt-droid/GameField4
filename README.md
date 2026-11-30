# ЛР4. Полиморфизм

### Основные игровые команды

```text
create unit <infantry|scout|tank|worker|medic> at <x>,<y>
move unit <id> to <x>,<y>
attack unit <id> target <id> | attack unit <id> building <id>
collect unit <id> from <resourceId>
heal unit <id медика> target <id> | heal unit <id> at <id госпиталя>
build <barracks|factory|powerplant|laboratory|warehouse|hospital> at <x>,<y>
research <attack_upgrade|armor_upgrade|unlock_tank>
distribute <wood|metal|energy> to <тип здания|id здания> <количество>
produce <unitType> in <buildingId>
stats | stats units | stats buildings | stats resources | stats research | stats map | stats unit <id>
next | next <n> | end turn
spawn enemy <unitType|buildingType> at <x>,<y>
undo | history | help | exit
```

## Структура файлов

| Часть проекта | Файлы |
|---|---|
| Событие и получатели журнала | `Logging.h`, `Logging.cpp` |
| Адаптеры формата | `LogFormatters.cpp` |
| Прокси журнала | `LoggingProxy.cpp` |
| Фасад, посредник и обработчики | `GameFacade.h`, `GameMediator.h`, `GameCore.cpp`, `Handler.h`, `Handlers.h`, `Handlers.cpp`, `InputParser.h` |
| Команды, история и снимок состояния | `Command.h`, `CommandHistory.h`, `Commands.cpp`, `GameSnapshot.h`, `GameSnapshot.cpp` |
| Игровые события и потоковый вывод объектов | `UnitSystem.cpp`, `Base.cpp`, `CombatSystem.cpp`, `NeutralObject.cpp`, `UnitEvent.h` |
| Карта, ландшафт и стратегии | `GameMap.h`, `GameWorld.cpp`, `TerrainProxy.h`, `TerrainTypes.h`, `InteractionStrategies.cpp` |
| Сборка, запуск и демонстрации | `Lab4.sln`, `Lab4.vcxproj`, `main.cpp`, `LoggingTests.cpp` |

## Владение объектами

- Один `LoggingProxy` используется фасадом и игровыми подсистемами через `shared_ptr`. Прокси владеет текущим получателем через `unique_ptr<ILogger>`.
- Прокси и получатель совместно используют форматтер через `shared_ptr<ILogFormatter>`. Выбранный формат сохраняется при смене получателя.
- `FileLogger` открывает файл в конструкторе. Поток `std::ofstream` закрывает его при уничтожении логгера, в том числе при смене получателя.
- Фасад и команды совместно владеют посредником. Слабые ссылки на посредника позволяют подсистемам сообщать о событиях без цикла владения. `GameMap` владеет клетками через `unique_ptr` и клонирует их при копировании.

## Проверки и демонстрация

Каждый блок ниже можно повторить с чистого запуска `--play`. Встроенные демонстрации в `LoggingTests.cpp` идут в одном сеансе, поэтому номера юнитов могут отличаться.

### 1. Текст в консоли

```text
set_logger console
set_format text
create unit infantry at 4,4
move unit 1 to 5,4
interact unit 1
spawn enemy infantry at 5,5
attack unit 1 target 2
```

В консоли появляются записи `USER`, `BASE`, `UNIT:Infantry`, `ENV` и `COMBAT`.

### 2. JSON в файле

```text
set_format json
set_logger file game_log.jsonl
build barracks at 3,3
set_logger console
```

В новом файле `game_log.jsonl` видны команда строительства и событие `BASE`. После переключения на консоль файл закрывается.

### 3. Отключение и повторное включение

```text
set_logger null
create unit worker at 6,4
set_logger console
stats units
```

Рабочий создаётся при отключённом журнале. После включения команда `stats units` снова записывается.

### 4. Смена формата во время игры

```text
create unit worker at 6,4
set_format csv
collect unit 1 from 1
next
set_format text
collect unit 1 from 1
```

Первая добыча записывается в CSV, вторая — в текстовом формате. Остаток дерева в лесопилке уменьшается с 300 до 250.

С сокращённым `main.cpp` все 30 проверок прошли в `Release | x64`. Они охватывают в том числе запись и закрытие файлов, ошибку записи, экранирование JSON и CSV, независимость копии карты и восстановление состояния после сбоя.

## Обработка ошибок и отмена

Обработчики ввода сообщают о неверном синтаксисе. Нарушение игровых правил возвращается как `CommandResult::fail()`. Если новый файл журнала не открывается, программа сообщает об ошибке и сохраняет текущий получатель.

Изменяющая игру команда сохраняет исходное состояние в `GameSnapshot`. При отказе или исключении состояние восстанавливается. Успешные действия сохраняются в `CommandHistory`, где доступна отмена последних 100 команд через `undo`. Уже записанные строки журнала сохраняются после отмены как история событий.
