# Third-party real IQ test fixture

`dump1090-modes1.bin` is the public raw IQ test capture `testfiles/modes1.bin`
from [antirez/dump1090](https://github.com/antirez/dump1090), included with the
user's approval for reproducible receiver-pipeline testing. The upstream
README identifies this file as a test recording. It is unsigned 8-bit
interleaved I/Q data sampled at 2.0 MS/s; the fixture is 713,736 bytes.

SHA-256:

```text
3A33E16025DA8669149C780075950B4E908CA036EA21F9583C113F60D5FB3094
```

The fixture is covered by the BSD 3-Clause license from the upstream
repository. Its complete copyright notice, conditions, and disclaimer are
preserved in [`BSD-3-Clause-LICENSE.txt`](BSD-3-Clause-LICENSE.txt). Source
redistributions must retain that notice, conditions, and disclaimer; binary
redistributions must reproduce them in accompanying documentation or other
materials. The copyright holder's or contributors' names may not be used to
endorse or promote derived products without prior written permission.

This notice applies only to the fixture and does not change the project's MIT
license.
