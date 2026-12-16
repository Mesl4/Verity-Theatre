USE [OK];
GO

-- 1) Актер с двумя ролями в ОДНОМ спектакле больше не считается конфликтом:
--    сравниваются только показы РАЗНЫХ спектаклей, идущие в одно и то же время.
ALTER TRIGGER [dbo].[TRG_Check_Actor_Schedule_Overlap]
ON [dbo].[Назначение]
AFTER INSERT, UPDATE
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (
        SELECT 1
        FROM inserted i
        JOIN dbo.Роль r_new            ON i.Код_роли = r_new.Код_роли
        JOIN dbo.Показ_спектакля p_new ON r_new.Код_спектакля = p_new.Код_спектакля
        JOIN dbo.Назначение o          ON o.id_актера = i.id_актера AND o.Код_роли <> i.Код_роли
        JOIN dbo.Роль r_o              ON o.Код_роли = r_o.Код_роли
        JOIN dbo.Показ_спектакля p_o   ON r_o.Код_спектакля = p_o.Код_спектакля
        WHERE r_new.Код_спектакля <> r_o.Код_спектакля
          AND p_new.Дата = p_o.Дата
          AND p_new.Время = p_o.Время
    )
    BEGIN
        RAISERROR(N'Ошибка: Один и тот же актер не может быть назначен на разные спектакли (показы), если их время проведения пересекается!', 16, 1);
        ROLLBACK TRANSACTION;
    END
END;
GO

-- 2) Заявку может оформить режиссер-постановщик ИЛИ сотрудник технического персонала
--    (тот, у кого в таблице Пользователь есть учетная запись с ролью staff).
--    Требует, чтобы таблица dbo.Пользователь уже была создана (create_users.sql).
ALTER TRIGGER [dbo].[TRG_Check_Director_Request]
ON [dbo].[Заявка]
AFTER INSERT, UPDATE
AS
BEGIN
    SET NOCOUNT ON;
    IF EXISTS (
        SELECT 1
        FROM inserted i
        JOIN dbo.Персонал p ON i.id_персонала = p.id_персонала
        WHERE p.Должность <> N'Режиссер-постановщик'
          AND NOT EXISTS (SELECT 1 FROM dbo.Пользователь u
                          WHERE u.id_персонала = i.id_персонала AND u.Роль = N'staff')
    )
    BEGIN
        RAISERROR(N'Ошибка: Формировать заявку может только «Режиссер-постановщик» или сотрудник технического персонала.', 16, 1);
        ROLLBACK TRANSACTION;
    END
END;
GO

-- ВНИМАНИЕ: ограничение CK_Requisit_Count создавать не нужно -
-- в таблице Реквизит нет колонки Количество (учет ведется поштучно по Инвентарный_код).
-- Ограничения CK_Actor_Age, CK_Spectacle_Duration и CK_Requisit_Value у вас уже созданы
-- и дублируют безымянные CHECK из CREATE TABLE; дубли можно удалить, на работу они не влияют.
