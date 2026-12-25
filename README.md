# Smart-Home-System
Academic project for the "Programming" course.

# Features
- Management of virtual devices
- Sensor emulation
- Automated scenarios
- Energy consumption monitoring
- Web interface

## Automation and power API

- `GET /api/scenarios` lists scenarios; `POST /api/scenarios` creates one.
- `POST /api/scenarios/{id}/enable` and `/disable` control a scenario.
- Triggers support `>=`, `<=`, and `motion_detected`. Numeric readings use `reading.value`; motion readings use `reading.motion`.
- Actions use `turn_on` or `turn_off` and exactly one of `target_id` or `target_type`. Optional `condition.device_state` accepts `on` or `off`.
- The scenario engine evaluates sensors about once per second and only reacts to threshold crossings or a false-to-true motion transition.
- `GET /api/energy/summary` reports current power in watts (`total_watts` and per-device values); it does not report accumulated energy.

# Technologies
- CMake
- C++
- Visual Studio
- GitHub
- Brazier

# Руководство по установке проекта

1) Если у вас пользователь имеет руссыки символы -> создать новый пользователь и назвать его на английском и работать уже с него. 
   НИКАКОЙ КИРИЛЛИЦЫ! иначе работать ничего не будет.
2) скачать CMake, vcpkg, postgre (ссылки даны ниже)
3) vcpkg качается как наш реп, просто сделать клон репозитория в какую-то папку на ваш выбор. после установки vcpkg нужно открыть консоль из папки vcpkg и выполнить команду bootstrap-vcpkg.bat 
1. после этого у вас выполнится уже полноценная установка vcpkg файлов и нужно добавить папку vcpkg в PATH и добавить в ROOT
4) так же внутри проекта лежит config-example.json, это пример конфига. Чтобы привести к работе, нужно скопировать содержимое этого файла, создать config.json и вставить скопированное в него.
5) так же внутри файла CMakePresets.json есть строчка "CMAKE_TOOLCHAIN_FILE": F:/dev/vcpkg/scripts/buildsystems/vcpkg.cmake Этот путь вам надо отредактировать под то, куда вы скачали vcpkg у себя на компьютере и так же прописать вплоть до файла vcpkg.cmake

## ссылки на источкини 

- https://cmake.org/download/ 
- https://github.com/microsoft/vcpkg 
- https://www.postgresql.org/download/	
