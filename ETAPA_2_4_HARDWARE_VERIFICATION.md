# Etapa 2.4 Hardware Verification

## Physical devices

- Physical Android handset: **NOT RUN**. Only `emulator-5554` (Android 17 / API 37 AVD) was attached.
- Physical RTL-SDR: **NOT RUN** in this stage.
- Live rtl_tcp endpoint: **NOT RUN**. The app tried its default loopback endpoint `127.0.0.1:1234`; no server was available and the UI correctly stayed in `Reconnecting`, with zero IQ counters.

## Offline data verification

### Public real-IQ fixture

**TESTED** via the OpenADSB Release probe, not a helper script:

```powershell
.\build-windows-etapa-1-9\core\Release\openadsb_rtl_tcp_probe.exe --replay-u8iq .\tests\core\fixtures\dump1090-modes1.bin
```

Exit 0; 356,868 processed samples, 728 preamble candidates, 207 candidate frames, 142 CRC-valid DF17 frames, 142 decoded messages, 1 tracked aircraft.

### Existing local capture

**TESTED** as offline file replay only:

```powershell
.\build-windows-etapa-1-9\core\Release\openadsb_rtl_tcp_probe.exe --replay-u8iq .\captures\live-rtl-sdr-20261230-01\samples.u8iq
```

Exit 0; 19,931,136-byte input, 9,965,568 processed samples, 145,591 preamble candidates, 79,635 candidate frames, 0 CRC-valid DF17, 0 decoded messages and 0 tracked aircraft. Replay does not establish that the receiver is currently connected to an SDR.

## Conclusion

The shared core still passes its licensed fixture regression. The Android service lifecycle ran on an AVD against an unavailable server and did not report false LIVE data. No claim of physical SDR reception, live Android ADS-B decoding or handset hardware verification is made.
