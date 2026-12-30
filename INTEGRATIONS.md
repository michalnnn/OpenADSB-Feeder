# Feeder integration status

No feeder output or third-party service integration is implemented. There is no Beast, SBS/BaseStation, AVR, JSON, FR24, ADS-B Exchange, TCP or UDP output code.

Future output adapters need explicit configuration, status, bounded queues, error reporting, reconnection behavior and tests against the documented target format. Do not include proprietary feeder code, undocumented protocols or credentials in the repository.

## Flightradar24 documentation check

The official [FR24 feeder manual (version 1.0, dated 2023-02-07)](https://www.flightradar24.com/blog/wp-content/uploads/2023/02/fr24feed-manual.pdf) documents `beast-tcp`, `avr-tcp`, `sbs1tcp` and direct USB receiver modes. It says to choose `avr-tcp` for a standalone software demodulator; `beast-tcp` is a network receiver configured with a host and port. The manual's Beast serial path specifies binary Beast output at 3 Mbit/s. This confirms that an officially configured feeder can consume a remote network receiver in documented input modes, subject to that feeder mode's format requirements.

The manual's supported operating systems are Linux ARM and Linux x86/x64; it does not list Android or establish an official Android feeder app/client. OpenADSB currently implements none of these network formats. An Android receiver server plus a separate supported Linux feeder client remains a possible architecture, not a tested compatibility claim. Any implementation must follow the official manual, use no proprietary FR24 code or undocumented protocol, and verify exact framing against the documented receiver mode.

## ADS-B Exchange documentation check

ADS-B Exchange's official [Feeder Hub](https://adsbexchange.com/community/feeder-hub/) currently advertises a Windows PC feeder installer and an Android-phone feeder app, both labeled beta. This documents the existence of ADS-B Exchange's own beta clients. It does not document a public SDK, API or protocol for OpenADSB to integrate with them, and it does not establish hardware support for this project. OpenADSB implements no ADS-B Exchange output. Do not infer a protocol or reuse their client code; wait for explicit official integration documentation or use a documented supported feeder path.

No dependencies or service licenses were accepted for this stage.
