# SMCCG-001 · Segundo formateo del texto de las alarmas

- Original `CommonGuiControl.dll` (`6fd40d05`). La ruta de escritura de celdas está en `0x10001D10` y `0x10005D60`. La ruta de dibujo está en `0x10001B20` y `0x10006100`.
- El port aplica una sola vez el formato variádico del llamador y pasa el resultado al control como texto literal. El dibujo también trata como literal el texto de la celda.
