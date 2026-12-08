# SMCUD-004 · Lectura de una sola palabra de 64 bits en inventarios

- Original `SR_UserData.dll` SHA-256 `3969a06df44e2669913dc520d8372fd39025244ccc1ef9982f1eeedcfba6f446`, `0x10013DB0`, `0x100106E0` y `0x100175E0` (rama 10).
- Los lectores del SMC consumen un campo de 64 bits tras el ID de referencia. El escritor `AQ_CharDataSelector_WriteItemList` del port emite dos campos de 64 bits antes del DWORD de datos.
- Se mantiene el itinerario de lectura del DLL. Al consumir una respuesta del escritor del port, el desfase puede producir una fila incorrecta o un rechazo por longitud.
