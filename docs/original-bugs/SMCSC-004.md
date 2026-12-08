# SMCSC-004: an unknown shard service type prints the shard record

- Original: ServerControl.dll f847dbbf (SMC plugin), `CArchitectureView` 0x10005500
- Rewrite: `CArchitectureView::DrawShardFigure` in
  `JMX_CommonServers/Tools/ServiceManager/Plugins/ServerControl/ArchitectureView.cpp`
- Severity: low

## What the original does

"Service Type : %s" gets "^4Operating", "^2Examine" or "^5Hidden" for the types 0, 1 and 2;
for any other value (0xB012 / 0xB011 store whatever byte the division manager sent) it passes
the `CERT_SHARD` pointer itself as the text.

## Effect

The figure shows the raw bytes of the shard record (its ID and farm bytes, then the name) up to
the first zero.

## Fix

Show the number (or "Unknown") for other types.
