# arena-dedicated

UDP-сервер для 2D PvP-арены на C++20 (Linux, macOS).

Клиенты шлют только input; сервер считает физику, матчи и snapshots. Игровой трафик — UDP, админка — TCP (`40001` по умолчанию).

## Сборка

Нужны g++ и make.

```bash
make
make test
```

Опционально: `make client`, `make loadbot`.

## Запуск

Сервер:

```bash
./arena-dedicated -c config.ini
# или
make run
```

Клиент:

```bash
./Tools/arena_client 127.0.0.1 40000 player_name
```

Нагрузка:

```bash
./Tools/load_bot 127.0.0.1 40000 100
```

## Admin

```bash
nc localhost 40001
```

Команды: `HELP`, `STATS`, `CLIENTS`, `MATCHES`, `MATCH <id>`, `KICK <id>`, `SHUTDOWN`, `LOGLEVEL <level>`.
