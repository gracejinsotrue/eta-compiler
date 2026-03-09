- Integrate tests to eth test harness. We gain the following:
    - Constant-folding Verification
    - Canonicalization Verification
    - Exact Output Verification

- Look into if it's possible for eth to verify if a test case correctly "FAILS"
    - Example: Accessing out-of-bounds should throw an out-of-bounds error