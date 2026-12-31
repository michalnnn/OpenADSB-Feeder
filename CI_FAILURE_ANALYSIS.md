# CI failure analysis – GitHub Actions run 14

## What the workflow actually verifies

The workflow file is .github/workflows/android.yml.

Its license step runs:

    bash scripts/check-licenses.sh

That script checks for the MIT project license, BSD-3-Clause fixture notice and clauses, fixture attribution in LICENSES.md, and the fixture SHA-256. It does not check whitespace.

A separate workflow step runs git diff --check on the changed commit range. This is the formatter/whitespace gate that reported the EOF blank lines and trailing spaces. Neither check was weakened, removed or suppressed.

## Failure A: whitespace

Before the repair, the commit-range command:

    git diff --check d6fbfa006a7ece5c424c7654382771f93bd70bd2^ d6fbfa006a7ece5c424c7654382771f93bd70bd2

returned exit code 1. Git reported a new blank line at EOF in .gitignore and these 21 Markdown reports:

- ADS_B_DECODER_REPORT.md
- ETAPA_1_10_COMPLETION_MATRIX.md
- ETAPA_1_10_REPORT.md
- ETAPA_1_3_REPORT.md
- ETAPA_1_4_EXECUTION_CHECKLIST.md
- ETAPA_1_7_COMPLETION_MATRIX.md
- ETAPA_1_7_REPORT.md
- ETAPA_1_8_COMPLETION_MATRIX.md
- ETAPA_1_8_REPORT.md
- ETAPA_1_9_COMPLETION_MATRIX.md
- ETAPA_1_9_REPORT.md
- IQ_PIPELINE_REPORT.md
- LIVE_IQ_DIAGNOSTICS.md
- LIVE_IQ_FORENSIC_ANALYSIS.md
- MULTIPLATFORM_BUILD_REPORT.md
- RTL_TCP_LICENSE_AND_SECURITY_REVIEW.md
- RTL_TCP_PROTOCOL_NOTES.md
- SDR_BACKEND_ARCHITECTURE.md
- SDR_BACKEND_REPORT.md
- SDR_LICENSE_AUDIT.md
- WINDOWS_TOOLCHAIN_REPORT.md

It also reported trailing whitespace on line 3 of ANDROID_LINT_CLEANUP_REPORT.md, after Date: 2026-12-30.

The repair trims only terminal newline characters in the listed files so each has one final newline. The Android date line had its trailing spaces removed. No report body, heading, license text or verification rule was changed.

After repair, both commands passed with exit code 0:

    git diff --check

    git diff --check d6fbfa006a7ece5c424c7654382771f93bd70bd2^

Git emitted LF/CRLF conversion warnings from the existing Windows checkout configuration; there were no whitespace errors. The second command checks the proposed working tree against d6fbfa0’s parent. The historical d6fbfa0^..d6fbfa0 range itself still contains the original committed violations because the commit and history were not rewritten.

The exact license verification was run after repair through installed Git for Windows Bash:

    & 'C:\Program Files\Git\bin\bash.exe' scripts/check-licenses.sh

Exit code 0:

    Project MIT license and BSD-3-Clause fixture notices verified.

The verification script and workflow are unchanged.

## Failure B: POSIX socket address length

In FakeRtlTcpServer’s constructor, address_length was declared as int before calling getsockname. That matches Winsock, whose third argument is int*, but not POSIX, whose third argument is socklen_t*. Ubuntu and macOS therefore rejected the pointer type.

The correction adds this test-file-only platform alias:

    _WIN32:       SocketAddressLength = int
    POSIX:        SocketAddressLength = socklen_t

The alias is used for bind’s value argument, the mutable getsockname length, and accept’s mutable length. The platform headers already provide the right types: winsock2.h/ws2tcpip.h on Windows, sys/socket.h and arpa/inet.h on POSIX. The code uses a normal typed length pointer and does not cast int* to socklen_t*.

Nearby socket code was reviewed. send/recv return types are handled under platform-specific branches, shutdown uses SD_BOTH versus SHUT_RDWR, and the production rtl_tcp client already has Windows/POSIX-specific socket and getsockopt handling. Its connect call passes an int-cast address length, as required by Winsock; POSIX converts that small resolved sockaddr length to socklen_t. This was not the reported pointer mismatch or a demonstrated CI failure, so production code was left unchanged. Existing loopback tests exercise bind, getsockname, accept, fragmented traffic, disconnect, reconnect and stop cancellation.

## Verification

- Windows CMake configure: PASS, exit code 0.
- Windows Release ALL_BUILD: PASS, exit code 0; rtl_tcp_client_tests.cpp compiled.
- Windows CTest: PASS, 3/3 tests.
- Fixture replay: PASS; 356868 samples, 728 preamble candidates, 207 candidate frames, 142 CRC-valid DF17, 142 decoded messages, 1 tracked aircraft.
- scripts/check-licenses.sh: PASS, exit code 0.
- git diff --check: PASS, exit code 0.
- Proposed working tree against d6fbfa0 parent: PASS.
- Linux configure/build/CTest: NOT RUN; WSL returned Wsl/E_ACCESSDENIED and no native Linux compiler/container was available.
- macOS configure/build/CTest: NOT RUN; no macOS host was available.
- Android build: NOT RUN; no Gradle command or wrapper was available.
- GitHub Actions after correction: NOT RUN; no commit or push was made.

No license, dependency, security check, fixture or capture was changed.
