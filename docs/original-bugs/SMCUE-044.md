# SMCUE-044 · Clear de Occupation deja elegido el nivel 2

- Original `SR_UserEdit.dll` 1c54ae02, `0x1001C3E0`.
- Port `CCharTrijobWindow::OnClear`.

Los niveles van en el combo del "1" al "7", en los elementos 0 a 6. Al crear la página se
elige el "1". Clear elige el elemento 1, que corresponde al nivel "2". El port conserva el
índice.
