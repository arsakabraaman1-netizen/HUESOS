# HUESOS Launcher — состояние на 29.12.2026

Основа: FreesmLauncher, коммит 8dc1f10. Лицензия GPL-3.0, уведомления сохранены.

## Сделано
- Бренд, версия 1.0.0, черновая иконка, тема HUESOS.
- Офлайн-профиль только при наличии Microsoft-аккаунта с игрой.
- Убраны кнопки Ely.by и сторонних серверов, получение ключа CurseForge из официального приложения.
- Удалены чужие ключи и адреса обновлений/новостей; метаданные версий берутся с meta.prismlauncher.org.

## Проверено (Linux, Qt из conda-forge)
- Release-сборка, 25/25 тестов, запуск мастера и главного окна.

## Не сделано / не проверено
- Новое главное окно с боковой панелью и страницами.
- Сборка Windows, установщик, вход, установка и запуск Minecraft.
- Новости, macOS-иконка, остатки имени Freesm, workflows в .github.

## Сборка (Windows)
Нужны Visual Studio 2022, CMake, Ninja, Qt 6.8+ (qt5compat, qtimageformats, qtnetworkauth) и JDK.
Инструкция по зависимостям: https://prismlauncher.org/wiki/development/build-instructions/
Свои ключи: -DLauncher_MSA_CLIENT_ID=... -DLauncher_CURSEFORGE_API_KEY=...

## Как получить установщик Windows
1. Создайте репозиторий на GitHub и загрузите в него всё содержимое архива, включая папку .github.
2. Для входа: Settings → Secrets and variables → Actions → Variables → MSA_CLIENT_ID.
3. Вкладка Actions → HUESOS Windows x64 → Run workflow.
4. Скачайте артефакт HUESOS-Setup или HUESOS-Portable.

Этот сценарий ещё ни разу не запускался: при ошибке пришлите лог.
