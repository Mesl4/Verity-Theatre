-- Verity: простая таблица пользователей
-- Выполнить один раз в SSMS (база OK).
USE [OK];
GO

CREATE TABLE dbo.Пользователь (
    id_пользователя INT IDENTITY(1,1) PRIMARY KEY,
    Логин           NVARCHAR(50) NOT NULL UNIQUE,
    Пароль          NVARCHAR(50) NOT NULL,
    Роль            NVARCHAR(10) NOT NULL CHECK (Роль IN (N'admin', N'actor', N'staff')),
    Id_актера       INT NULL REFERENCES dbo.Актер(Id_актера),        -- только для actor
    id_персонала    INT NULL REFERENCES dbo.Персонал(id_персонала)   -- только для staff
);
GO

-- Тестовые аккаунты
--   admin  / admin   - администрация
--   actor1 / actor   - первый актер из таблицы Актер
--   staff1 / staff   - костюмер (или первый сотрудник из таблицы Персонал)
INSERT INTO dbo.Пользователь (Логин, Пароль, Роль, Id_актера, id_персонала)
VALUES (N'admin', N'admin', N'admin', NULL, NULL);

INSERT INTO dbo.Пользователь (Логин, Пароль, Роль, Id_актера, id_персонала)
VALUES (N'actor1', N'actor', N'actor',
        (SELECT TOP 1 Id_актера FROM dbo.Актер ORDER BY Id_актера), NULL);

INSERT INTO dbo.Пользователь (Логин, Пароль, Роль, Id_актера, id_персонала)
VALUES (N'staff1', N'staff', N'staff', NULL,
        ISNULL((SELECT TOP 1 id_персонала FROM dbo.Персонал WHERE Должность = N'Костюмер' ORDER BY id_персонала),
               (SELECT TOP 1 id_персонала FROM dbo.Персонал ORDER BY id_персонала)));
GO
