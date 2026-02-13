import os
import subprocess
import sys

# Configuration
BINARY_PATH = "./build/etac"   
TEST_FOLDER = "./pa2"     # change these paths respective to whatever test folder you have
VERBOSE = True                  

# It it good if these tests fail 
EXPECTED_TO_FAIL = {
    "beauty.eta",
    "ex3.eta",
    "add.eta"
}

def run_tests():
    if not os.path.isfile(BINARY_PATH):
        print(f"Error: Binary not found at {BINARY_PATH}")
        return

    if not os.path.isdir(TEST_FOLDER):
        print(f"Error: Test folder not found at {TEST_FOLDER}")
        return

    files = [f for f in os.listdir(TEST_FOLDER) if f.endswith('.eta')]
    files.sort()

    passed = 0
    failed = 0
    xfail = 0  # Track expected failures

    print(f"--- Running {len(files)} tests ---")

    for filename in files:
        file_path = os.path.join(TEST_FOLDER, filename)
        is_xfail_case = filename in EXPECTED_TO_FAIL
        
        try:
            result = subprocess.run(
                [BINARY_PATH, file_path],
                capture_output=True,
                text=True
            )

            # Logic: If returncode is 0, it passed the parser.
            # If it's in our fail list, it's actually an "XPASS" (Unexpected Pass)
            if result.returncode == 0:
                if is_xfail_case:
                    print(f"[XPASS] {filename} (Was expected to fail, but passed!)")
                    # We'll count this as a pass for now, but highlight it
                    passed += 1
                else:
                    print(f"[PASS]  {filename}")
                    passed += 1
            else:
                if is_xfail_case:
                    print(f"[XFAIL] {filename} (Expectedly failed)")
                    xfail += 1
                else:
                    print(f"[FAIL]  {filename}")
                    if VERBOSE:
                        print(f"      Error output: {result.stderr.strip()}")
                    failed += 1

        except Exception as e:
            print(f"[ERROR] Could not run {filename}: {str(e)}")

    print("-" * 30)
    print(f"Summary: {passed} passed, {failed} failed, {xfail} expected failures.")
    
    # Optional: Exit with error code if there are unexpected failures
    if failed > 0:
        sys.exit(1)

if __name__ == "__main__":
    run_tests()