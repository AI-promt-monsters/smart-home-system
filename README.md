# Smart-Home-System
Academic project for the "Programming" course.

# Features
- Management of virtual devices
- Sensor emulation
- Automated scenarios
- Energy consumption monitoring
- Web interface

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
