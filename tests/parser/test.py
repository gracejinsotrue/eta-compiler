import os
import subprocess
import difflib
import sys

# Configuration
# Ensure this path is correct relative to where you run this script
COMPILER_PATH = "../../build/etac" 
TEST_DIR = "./test-files/"

def run_test(filename):
    # Full path to the input file (e.g., "./test-files/simple.eta")
    filepath = os.path.join(TEST_DIR, filename)
    
    # Expected "Golden" file path (e.g., "./test-files/simple.sexp")
    expected_path = filepath.replace(".eta", ".sexp")
    
    # Calculate the name of the output file your binary will generate.
    # If input is "simple.eta", your binary generates "simple.parsed" in the CWD.
    file_basename = os.path.splitext(filename)[0]
    generated_output_path = f"{file_basename}.parsed"

    # 1. Run the compiler
    # We pass 'cwd=os.getcwd()' to be explicit, though it's the default.
    result = subprocess.run(
        [COMPILER_PATH, filepath], 
        capture_output=True, 
        text=True
    )
    
    # Check for compiler crash/failure
    if result.returncode != 0:
        print(f"❌ {filename}: Crashed or returned error code {result.returncode}")
        print(f"   Stderr: {result.stderr}")
        return False

    # 2. Read the actual output from the generated .parsed file
    if not os.path.exists(generated_output_path):
        print(f"❌ {filename}: Output file '{generated_output_path}' was not created.")
        return False

    with open(generated_output_path, "r") as f:
        actual_output = f.read().strip()

    # 3. Cleanup: Remove the generated .parsed file to keep directory clean
    try:
        os.remove(generated_output_path)
    except OSError:
        pass

    # 4. Check if Golden file exists (Create if missing)
    if not os.path.exists(expected_path):
        print(f"⚠️  {filename}: No expected output file found. Creating '{expected_path}'...")
        with open(expected_path, "w") as f:
            f.write(actual_output)
        return True

    # 5. Read Golden file
    with open(expected_path, "r") as f:
        expected_output = f.read().strip()

    # 6. Compare
    if actual_output == expected_output:
        print(f"✅ {filename}")
        return True
    else:
        print(f"❌ {filename}: Output mismatch")
        print(f"   Expected Location: {expected_path}")
        
        # Print diff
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

files = [f for f in os.listdir(TEST_DIR) if f.endswith(".eta")]
files.sort() # Sort files for consistent output order

if not files:
    print(f"No .eta files found in {TEST_DIR}")
    sys.exit(0)

print(f"Running tests on {len(files)} files...")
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