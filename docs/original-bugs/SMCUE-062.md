# SMCUE-062 · La tabla de mensajes del plugin mezcla CMsg y CMassiveMsg y no cubre 0xFFFF

- Original `SR_UserEdit.dll` 1c54ae02, `CMainWindow` `0x10001000` (constructor), `0x10001680`
  (`OnMsg`), `0x10001720` (0xB411) y `0x100018A0` (0x8007).
- Port `Plugins/SR_UserEdit/MainWindow.cpp` (`OnMsg`, `OnAccountReply`, `OnEditReply`).

`CMainWindow` guarda en +112 una tabla de 65535 manejadores por opcode. El constructor solo
rellena 0xB203, 0x8007 y 0xB411. `OnMsg` busca el opcode en esa tabla tanto para un `CMsg` como
para un `CMassiveMsg`. Llama al manejador con el otro puntero a NULL:

- un `CMsg` 0x8007 llega a la respuesta de los editores, que lee de un `CMassiveMsg` NULL;
- un `CMassiveMsg` 0xB411 llega a la respuesta de la cuenta, que lee de un `CMsg` NULL.

En los dos casos el plugin cae. Además, el índice no se comprueba: el opcode 0xFFFF lee la
primera palabra de la ventana de pestañas que sigue a la tabla (su vtable) y la llama. Solo
pasa si la consola entrega al plugin uno de esos mensajes. El port conserva la tabla y el
despacho.
