import os
import subprocess
import difflib
import sys

# Configuration
COMPILER_PATH = "../../build/etac" 
TEST_DIR = "./test-files/"

# Set of files expected to fail compilation (e.g. syntax errors)
EXPECTED_FAILURES = {
    "syntax_error.eta",
    "bad_types.eti",
    # Add filenames here that SHOULD fail
}

def run_test(filename):
    filepath = os.path.join(TEST_DIR, filename)
    
    # Determine expected output extension based on input
    # .eta -> .sexp
    # .eti -> .sexp (Assuming interface files also output s-expressions)
    expected_path = os.path.splitext(filepath)[0] + ".sexp"
    
    file_basename = os.path.splitext(filename)[0]
    generated_output_path = f"{file_basename}.parsed"
    
    # Check if this file is expected to fail
    expect_fail = filename in EXPECTED_FAILURES

    # 1. Run the compiler
    result = subprocess.run(
        [COMPILER_PATH, "--parse", filepath], 
        capture_output=True, 
        text=True
    )
    
    # 2. Handle Expected Failures (XFAIL)
    if expect_fail:
        if result.returncode != 0:
            print(f"✅ {filename} (XFAIL - Failed as expected)")
            return True
        else:
            print(f"❌ {filename}: XPASS - Expected failure but compilation succeeded!")
            return False

    # 3. Handle Normal Tests (Pass)
    if result.returncode != 0:
        print(f"❌ {filename}: Crashed or returned error code {result.returncode}")
        print(f"   Stderr: {result.stderr}")
        return False

    if not os.path.exists(generated_output_path):
        print(f"❌ {filename}: Output file '{generated_output_path}' was not created.")
        return False

    with open(generated_output_path, "r") as f:
        actual_output = f.read().strip()

    # Cleanup
    try:
        os.remove(generated_output_path)
    except OSError:
        pass

    # 4. Check/Create Golden file
    if not os.path.exists(expected_path):
        print(f"⚠️  {filename}: No expected output file found. Creating '{expected_path}'...")
        with open(expected_path, "w") as f:
            f.write(actual_output)
        return True

    with open(expected_path, "r") as f:
        expected_output = f.read().strip()

    # 5. Compare
    if actual_output == expected_output:
        print(f"✅ {filename}")
        return True
    else:
        print(f"❌ {filename}: Output mismatch")
        
        diff = difflib.unified_diff(
            expected_output.splitlines(), 
            actual_output.splitlines(), 
            fromfile='Expected', 
            tofile='Actual',
            lineterm=''
        )
        for line in diff:
            print(line)
        return False

# Main loop
if not os.path.exists(TEST_DIR):
    print(f"Error: Test directory '{TEST_DIR}' does not exist.")
    sys.exit(1)

# --- CHANGED: Now looks for both .eta and .eti files ---
files = [f for f in os.listdir(TEST_DIR) if f.endswith(".eta") or f.endswith(".eti")]
files.sort()

if not files:
    print(f"No .eta or .eti files found in {TEST_DIR}")
    sys.exit(0)

print(f"Running parser tests on {len(files)} files...")
failed = 0
for f in files:
    if not run_test(f):
        failed += 1

print("-" * 30)
if failed > 0:
    print(f"FAILED: {failed}/{len(files)} tests failed.")
    sys.exit(1)
else:
    print("SUCCESS: All tests passed!")