# SMCST-002 · Un fallo de relay ajeno vuelve a habilitar la consulta

En SR_Statistics.dll, el constructor 0x10001850 instala 0x10004240 en la ranura de mensaje 0xB203. El callback adelanta el cursor del CMsg al final y llama a 0x10003650 para habilitar Shard, Target y Query. Ese callback no compara el cuerpo ni el opcode de la consulta.

El port conserva este efecto en `CStatisticsWindow::OnMsg`. El callback se comprobó directamente en los bytes de la DLL original.
