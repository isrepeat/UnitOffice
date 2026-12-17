# Форма PersonalEventsBuilder в LastRefact

[EventModeCatalog](../../Sources/PersonalEventsBuilder.Core/EventModeCatalog.cpp) перечисляет режимы и дополнительные группы полей каждого режима. [FormComposition](../../Sources/PersonalEventsBuilder.Core/Presentation/Form/Composition/FormComposition.p.h) задаёт общую строку, кнопки и положение дополнительных групп. В описаниях полей остались идентификатор региона, ключ подписи и необязательная позиция колонки.

[EventBuilder](../../Sources/PersonalEventsBuilder.Core/EventBuilder.cpp) хранит раскладку каждого посещённого режима до закрытия страницы. При переключении между режимами введённый текст сохраняется. Дополнительный документ получает отдельную группу полей.

[FormFieldDesc](../../Includes/PersonalEventsBuilder.Core/UnitOffice/PersonalEventsBuilder.Core/Presentation/Form/FormFieldDesc.h) хранит текст поля совместно с копиями этого поля в WinRT. Загрузка книг, поиск кандидатов, привязки предметной модели и предпросмотр в этой ветке удалены.

## Проверка

После сборки Debug x64 из корня репозитория в x64 Native Tools Command Prompt выполните

```cmd
cl /EHsc /std:c++20 /utf-8 /MDd /I Includes\PersonalEventsBuilder.Core ^
  /Fo!artifacts\FormLayoutTest.obj /Fe!artifacts\FormLayoutTest.exe Tests\PersonalEventsBuilder\FormLayout.cpp ^
  !artifacts\projects\x64\msbuild\UnitOffice.PersonalEventsBuilder.Core.Static\Debug\bin\UnitOffice.PersonalEventsBuilder.Core.Static.lib
!artifacts\FormLayoutTest.exe
```