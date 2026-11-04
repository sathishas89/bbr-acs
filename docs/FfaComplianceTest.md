# EBBR FF-A Version Compatibility Application

`FfaComplianceTest.efi` is a standalone AArch64 UEFI application for the FF-A
version requirement in EBBR 2.4.0, section 3.2.2. It calls `FFA_VERSION(1.2)`
directly through SMC and checks the returned version. The provisional pass rule
accepts valid versions greater than or equal to 1.2. Full FF-A conformance requires
additional tests.

## Platform Prerequisites

The FF-A version compatibility test is applicable to AArch64 platforms
implementing FF-A, as specified in EBBR 2.4.0, section 3.2.2.

It is the platform partner's responsibility to:

- Enable and initialize FF-A support in the platform's privileged or secure
  firmware (e.g., TF-A).
- Ensure that the Non-secure physical FF-A interface is accessible from the UEFI
  environment through SMC.

### U-Boot configuration

For platforms using U-Boot's native FF-A support, enable the following
configuration in the platform defconfig:

```ini
CONFIG_ARM_FFA_TRANSPORT=y
```

The following configuration may optionally be enabled for FF-A diagnostics:

```ini
CONFIG_CMD_ARMFFA=y
```

Refer to the [U-Boot FF-A documentation](https://docs.u-boot.org/en/latest/arch/arm64.ffa.html)
for further details.

Enabling `CONFIG_ARM_FFA_TRANSPORT` alone does not guarantee FF-A 1.2
compatibility. Partners must ensure that the underlying secure firmware supports
a compatible FF-A version and that the caller context permits version 1.2
negotiation. U-Boot's FF-A driver and diagnostics can negotiate a version and
invoke other FF-A interfaces before the application runs; partners must account
for these clients when preparing the boot flow.

The ACS application invokes the `FFA_VERSION` ABI directly through SMC and does
not depend on the U-Boot FF-A driver. It assumes that the required platform
initialization is complete and does not initialize FF-A, modify firmware
configuration, or reset the FF-A version negotiation state.

On platforms that do not implement FF-A, this requirement is not applicable. An
INCONCLUSIVE result requires partner investigation and must not be interpreted
as PASS.

## Test flow

1. Zero the SMC argument structure so that unused fields are zero.
2. Set `w0 = ARM_FID_FFA_VERSION` (`0x84000063`) and `w1 = 0x00010002` (1.2).
3. Call `ArmCallSmc()` once and read the response from `w0`.
4. Extract the major and minor versions from the response.
5. Compare the valid encoded version with 1.2, then report the result using the
   rules below.

| Response | FFA001 result | EFI status |
| --- | --- | --- |
| Valid version >= 1.2, including a later major version | PASS (provisional policy) | `EFI_SUCCESS` |
| Valid version below 1.2, including 1.0 and 1.1 | FAIL | `EFI_INCOMPATIBLE_VERSION` |
| `NOT_SUPPORTED` | INCONCLUSIVE | `EFI_NOT_READY` |
| `DENIED` (unexpected for this interface) | INCONCLUSIVE | `EFI_NOT_READY` |
| Malformed version, including bit 31 set or major version zero | FAIL | `EFI_COMPROMISED_DATA` |

`NOT_SUPPORTED` alone cannot distinguish FF-A absence from an unsupported caller
version (FF-A section 13.2, Table 13.6, and section 13.2.2). The application
reports INCONCLUSIVE and never infers SKIP. The partner must establish
applicability and investigate whether caller version 1.2 is supported.

`DENIED` is not a defined `FFA_VERSION` response in Table 13.6. The application
reports INCONCLUSIVE and the partner must investigate the platform's FF-A setup
and SMC access.

The provisional comparison accepts a numerically greater major version, such as
2.0. FF-A DEN0077A v1.2, section 13.2.1, defines compatibility using equal major
versions and a callee minor version at least as large as the caller's. EBBR 2.4.0,
section 3.2.2, requires compatibility with caller 1.2. Therefore, a PASS for a
different major version under the provisional policy does not establish
specification-defined caller 1.2 compatibility.

## Build

The application is included in the EBBR standalone build. From `ebbr/scripts`:

```bash
./build-scripts/get_ebbr_source.sh
./build-scripts/build_ebbr.sh
```

To build only this application, initialize the EDK II build environment, include
the BBR repository root in `PACKAGES_PATH`, and run:

```bash
export PACKAGES_PATH="${WORKSPACE}:/absolute/path/to/bbr-acs"
export GCC5_AARCH64_PREFIX=aarch64-linux-gnu-
build -a AARCH64 -b DEBUG -t GCC5 \
    -p ebbr/uefi_app/FfaComplianceTest/FfaComplianceTest.dsc
```

The application initializes the `ArmSmcLib` argument structure without depending
on a fixed structure size. The application build output location is:

```text
ebbr/scripts/edk2/Build/FfaComplianceTest/Default/DEBUG_GCC5/AARCH64/FfaComplianceTest.efi
```

Release builds use `RELEASE_GCC5`. The full SystemReady (`F`) build signs the
application with the configured test keys.

## Run and collect results

Launch the application from a UEFI boot manager or the UEFI Shell:

```text
Shell> fs0:
FS0:\> FfaComplianceTest.efi
```

The application takes no arguments and prints to the UEFI console. Shell output
can be captured with:

```text
FfaComplianceTest.efi > fs0:\FfaComplianceTest.log
```

Each check prints its test ID and result. The final summary includes pass, fail,
skip, and inconclusive counters and an `FFA_RESULT` line. Only an overall PASS
returns `EFI_SUCCESS`. ACS result collection must preserve FAIL and INCONCLUSIVE;
a missing log or summary must not count as PASS.
Only `EFI_SUCCESS` from a check counts as PASS; unexpected EFI warning statuses
count as INCONCLUSIVE.

## References

- [EBBR 2.4.0 privileged or secure firmware requirements](https://github.com/ARM-software/ebbr/blob/v2.4.0/source/chapter3-secureworld.rst)
- [Arm Firmware Framework for Arm A-profile, DEN0077A](https://documentation-service.arm.com/static/66aa53910469d5197d40b78d)