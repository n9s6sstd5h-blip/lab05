# Отчет по лабораторной работе №5
## Тестирование C++-проекта на примере GTest, GMock и Coveralls

**Студент:** n9s6sstd5h-blip  
**Дата выполнения:** 20.05.2026  
**Репозиторий:** https://github.com/n9s6sstd5h-blip/lab05.git

---

## 1. Подготовка и настройка

### 1.1 Получение задания

```bash
git clone https://github.com/tp-labs/lab05.git lab05
cd lab05
```

**Листинг вывода:**
```text
Cloning into 'lab05'...
```

### 1.2 Использование лабораторной работы №4 как основы

По инструкции лабораторной работы №5 проект создается на основе предыдущей лабораторной работы.

```bash
rsync -a ../lab04/ ./ \
  --exclude .git \
  --exclude _build \
  --exclude _install \
  --exclude REPORT.md \
  --exclude README.md
```

В проект были перенесены:

```text
CMakeLists.txt
.travis.yml
appveyor.yml
formatter_lib/
formatter_ex_lib/
solver_lib/
hello_world_application/
solver_application/
```

### 1.3 Исходники библиотеки banking

В репозитории задания уже содержалась папка `banking`:

```text
banking/Account.h
banking/Account.cpp
banking/Transaction.h
banking/Transaction.cpp
```

---

## 2. Настройка CMake

### 2.1 Корневой CMakeLists.txt

В корневой `CMakeLists.txt` были добавлены опции для тестов и покрытия:

```cmake
option(BUILD_TESTS "Build tests" OFF)
option(ENABLE_COVERAGE "Enable coverage" OFF)

if(ENABLE_COVERAGE AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(--coverage -O0 -g)
    add_link_options(--coverage)
endif()
```

Также была подключена библиотека `banking`:

```cmake
add_subdirectory(banking)
```

Для тестов используется GoogleTest/GoogleMock через `FetchContent`:

```cmake
if(BUILD_TESTS)
    enable_testing()

    include(FetchContent)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/release-1.12.1.zip
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    add_executable(check tests/banking_tests.cpp)
    target_link_libraries(check PRIVATE banking gtest_main gmock)

    add_test(NAME check COMMAND check)
endif()
```

### 2.2 CMakeLists.txt для banking

Для библиотеки `banking` был создан файл `banking/CMakeLists.txt`.

```cmake
add_library(banking STATIC
    Account.cpp
    Transaction.cpp
)

target_include_directories(banking PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

install(TARGETS banking
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
)

install(FILES
    Account.h
    Transaction.h
    DESTINATION include
)
```

---

## 3. Исправление логики Transaction

В исходном файле `Transaction.cpp` операция перевода списывала деньги не с отправителя, а с получателя.  
Логика была исправлена: теперь сумма и комиссия списываются со счета `from`, после чего сумма зачисляется на счет `to`.

```cpp
if (!Debit(from, sum + fee_)) return false;

Credit(to, sum);
SaveToDataBase(from, to, sum);
return true;
```

---

## 4. Модульные тесты

### 4.1 Создание tests/banking_tests.cpp

Были созданы тесты для классов `Account` и `Transaction`.

Проверяются:

1. Хранение `id` и начального баланса.
2. Изменение баланса только после блокировки счета.
3. Ошибка при повторной блокировке.
4. Комиссия транзакции.
5. Ошибки при переводе на тот же счет, отрицательной и слишком маленькой сумме.
6. Отказ при слишком большой комиссии.
7. Отказ при недостаточном балансе.
8. Успешный перевод с учетом комиссии.
9. Порядок блокировки, списания, зачисления и разблокировки через mock-объекты.

### 4.2 Mock-объекты

Для проверки взаимодействий был создан mock-класс `MockAccount`.

```cpp
class MockAccount : public Account {
 public:
  MockAccount(int id, int balance) : Account(id, balance) {}

  MOCK_METHOD(int, GetBalance, (), (const, override));
  MOCK_METHOD(void, ChangeBalance, (int diff), (override));
  MOCK_METHOD(void, Lock, (), (override));
  MOCK_METHOD(void, Unlock, (), (override));
};
```

Также был создан тестовый наследник `Transaction`, позволяющий проверить вызов `SaveToDataBase`.

```cpp
class TestTransaction : public Transaction {
 public:
  MOCK_METHOD(void, SaveToDataBase, (Account& from, Account& to, int sum), (override));
};
```

---

## 5. Настройка Travis CI и Coveralls

### 5.1 Обновление .travis.yml

В `.travis.yml` была включена сборка с тестами и покрытием:

```yaml
language: cpp
dist: focal

compiler:
  - gcc
  - clang

addons:
  apt:
    packages:
      - lcov

script:
  - cmake -S . -B _build -DCMAKE_INSTALL_PREFIX=_install -DBUILD_TESTS=ON -DENABLE_COVERAGE=ON
  - cmake --build _build
  - cmake --build _build --target test -- ARGS=--verbose
  - cmake --build _build --target install
  - ./_build/hello_world_application/hello_world
  - printf "1 -3 2\n" | ./_build/solver_application/solver
```

После успешной сборки для компилятора `g++` формируется файл покрытия и отправляется в Coveralls:

```yaml
after_success:
  - if [ "$CXX" = "g++" ]; then lcov --directory _build --capture --output-file coverage.info; fi
  - if [ "$CXX" = "g++" ]; then lcov --remove coverage.info '/usr/*' '*/_deps/*' '*/tests/*' --output-file coverage.info; fi
  - if [ "$CXX" = "g++" ]; then gem install coveralls-lcov; fi
  - if [ "$CXX" = "g++" ]; then coveralls-lcov coverage.info; fi
```

### 5.2 Значки в README.md

В начало `README.md` были добавлены значки Travis CI, AppVeyor и Coveralls.

```markdown
[![Build Status](https://app.travis-ci.com/n9s6sstd5h-blip/lab05.svg?branch=main)](https://app.travis-ci.com/n9s6sstd5h-blip/lab05)
[![Build status](https://ci.appveyor.com/api/projects/status/github/n9s6sstd5h-blip/lab05?branch=main&svg=true)](https://ci.appveyor.com/project/n9s6sstd5h-blip/lab05)
[![Coverage Status](https://coveralls.io/repos/github/n9s6sstd5h-blip/lab05/badge.svg?branch=main)](https://coveralls.io/github/n9s6sstd5h-blip/lab05?branch=main)
```

---

## 6. Настройка AppVeyor

Для Windows-сборки был обновлен `appveyor.yml`.

```yaml
image: Visual Studio 2022

platform:
  - x64

configuration:
  - Release

before_build:
  - cmake -S . -B _build -G "Visual Studio 17 2022" -A x64 -DCMAKE_INSTALL_PREFIX=_install -DBUILD_TESTS=ON

build_script:
  - cmake --build _build --config Release
  - cmake --build _build --config Release --target RUN_TESTS
  - cmake --build _build --config Release --target install
```

---

## 7. Локальная проверка

### 7.1 Конфигурация

```bash
cmake -S . -B _verify_build -DCMAKE_INSTALL_PREFIX=_install -DBUILD_TESTS=ON
```

**Листинг вывода:**
```text
-- The C compiler identification is AppleClang 21.0.0.21000099
-- The CXX compiler identification is AppleClang 21.0.0.21000099
-- Configuring done
-- Generating done
-- Build files have been written to: .../lab05/_verify_build
```

### 7.2 Сборка

```bash
cmake --build _verify_build
```

**Листинг вывода:**
```text
[ 17%] Built target gtest_main
[ 30%] Built target banking
[ 47%] Built target check
[ 56%] Built target formatter
[ 65%] Built target formatter_ex
[ 73%] Built target solver_lib
[ 82%] Built target hello_world
[ 91%] Built target solver
[100%] Built target gmock_main
```

### 7.3 Запуск тестов

```bash
cmake --build _verify_build --target test -- ARGS=--verbose
```

**Листинг вывода:**
```text
[==========] Running 12 tests from 2 test suites.
[----------] 3 tests from Account
[----------] 9 tests from Transaction
[==========] 12 tests from 2 test suites ran.
[  PASSED  ] 12 tests.

100% tests passed, 0 tests failed out of 1
```

### 7.4 Установка

```bash
cmake --build _verify_build --target install
```

**Листинг вывода:**
```text
-- Installing: _install/lib/libformatter.a
-- Installing: _install/include/formatter.h
-- Installing: _install/lib/libformatter_ex.a
-- Installing: _install/include/formatter_ex.h
-- Installing: _install/lib/libsolver_lib.a
-- Installing: _install/include/solver.h
-- Installing: _install/bin/hello_world
-- Installing: _install/bin/solver
-- Installing: _install/lib/libbanking.a
-- Installing: _install/include/Account.h
-- Installing: _install/include/Transaction.h
```

### 7.5 Запуск приложений из ЛР4

```bash
./_verify_build/hello_world_application/hello_world
```

**Листинг вывода:**
```text
-------------------------
hello, world!
-------------------------
```

```bash
printf '1 -3 2\n' | ./_verify_build/solver_application/solver
```

**Листинг вывода:**
```text
-------------------------
x1 = 1.000000
-------------------------
-------------------------
x2 = 2.000000
-------------------------
```

---

## 8. Публикация на GitHub

```bash
git init -b main
git add .
git commit -m "complete lab05"
git remote add origin https://github.com/n9s6sstd5h-blip/lab05.git
git push -u origin main
```

Результат опубликован в репозитории:

```text
https://github.com/n9s6sstd5h-blip/lab05.git
```

---

## 9. Выводы

В ходе выполнения лабораторной работы были изучены и применены:

1. Подключение GoogleTest и GoogleMock к CMake-проекту.
2. Создание статической библиотеки `banking`.
3. Написание модульных тестов для классов `Account` и `Transaction`.
4. Использование mock-объектов для проверки взаимодействий.
5. Настройка запуска тестов через CTest.
6. Настройка Travis CI с тестами и сбором покрытия.
7. Настройка Coveralls для публикации покрытия.
8. Обновление AppVeyor для Windows-сборки с тестами.

Проект успешно конфигурируется, собирается, устанавливается, а все тесты проходят.
