# SMCUE-064 · Validación de Char Stat.

- Módulo `smc-sr_useredit`
- Evidencia en `0x1000F280`, `0x1000F0C0` y `0x1000F8B0`

El original deshabilita los campos antes de leerlos. Cuando falla la
conversión, restablece el texto del botón `Validate!` y deja los campos
bloqueados. Antes de enviar la actualización, el predicado usa
`maximum <= 0 && maximum <= experience` para decidir si debe omitirla.
Un máximo positivo permite enviar una experiencia superior al máximo.
El port conserva ambas condiciones.
