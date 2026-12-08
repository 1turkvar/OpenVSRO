# SMCUL-003 · Cash Log intenta desactivar otro control al repetir una página

| Campo | Valor |
|---|---|
| Módulo | `SR_UserLog.dll` |
| Función | `CCashLogWindow::ReadReply`, `0x10001E60` |
| Estado | Conservado. |

Al recibir una página completa cuyo último minuto coincide con el cursor, la rama original llama al método virtual de habilitación con el identificador 1008. El botón «Query More» de Cash Log, diálogo 105, tiene el identificador 1023. El diálogo 105 carece del control 1008.

La rama se verifica en `REF/descompilado/SR_UserLog-cacc1e1d/1000.c`. Los controles se verifican en el diálogo 105 exportado con `rsrc2rc.py`.
