# mydiff

Утилита для сравнения двух текстовых файлов с использованием алгоритма Майерса (Myers Diff).

## 1. Требования

- CMake 3.14 или новее.
- Компилятор с поддержкой C++20 (GCC / Clang).
- GoogleTest для запуска тестов.

Если GoogleTest не установлен, CMake автоматически загрузит его при конфигурации проекта. Для этого потребуется подключение к интернету.

## 2. Компиляция

Из корневой директории проекта выполните:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
```

После сборки появятся два исполняемых файла:

- `build/mydiff` — программа сравнения файлов.
- `build/diff_test` — набор автоматических тестов.

## 3. Запуск mydiff

Для сравнения двух файлов:

```bash
./build/mydiff file1.txt file2.txt
```

## 4. Запуск тестов

Запустить все тесты напрямую:

```bash
./build/diff_test
```

Либо через CTest:

```bash
ctest --test-dir build --output-on-failure
```

## 5. Повторная сборка

После изменения исходного кода достаточно выполнить:

```bash
cmake --build build -j$(nproc)
```

Для полной очистки и повторной конфигурации:

```bash
rm -rf build
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
```
