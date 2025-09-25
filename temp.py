import os
import zipfile
import csv
from collections import defaultdict

# Read table names from file
def read_table_names(filename='TABLE_NAME111.txt'):
    if not os.path.exists(filename):
        print(f"❌ Table names file not found: {filename}")
        return []
    with open(filename, 'r') as f:
        return [line.strip().upper() for line in f if line.strip()]

# Unzip file if not already unzipped
def unzip_file(zip_filename='XXSITA_OAF_FILES (2).zip', extract_to='unzipped_oaf'):
    if os.path.exists(extract_to):
        print(f"📂 Folder '{extract_to}' already exists. Skipping unzip.")
        return
    print(f"📦 Unzipping '{zip_filename}' into '{extract_to}'...")
    with zipfile.ZipFile(zip_filename, 'r') as zip_ref:
        zip_ref.extractall(extract_to)
    print("✅ Unzip complete.")

# Check if a file is binary
def is_binary_file(file_path):
    try:
        with open(file_path, 'rb') as file:
            chunk = file.read(1024)
            return b'\0' in chunk
    except:
        return True

# Search files for table names
def search_files_for_tables(root_dir, table_names):
    table_usage = defaultdict(set)  # table_name -> set of file paths

    for dirpath, _, filenames in os.walk(root_dir):
        for filename in filenames:
            file_path = os.path.join(dirpath, filename)

            if is_binary_file(file_path):
                continue  # Skip binary files

            try:
                with open(file_path, 'r', encoding='utf-8', errors='ignore') as file:
                    content = file.read().upper()
                    for table in table_names:
                        if table in content:
                            table_usage[table].add(file_path)
            except Exception as e:
                print(f"⚠️ Could not read {file_path}: {e}")
    
    return table_usage

# Print results to console
def print_results(table_usage):
    if not table_usage:
        print("❌ No matches found.")
        return

    print("\n=== TABLE USAGE RESULTS ===")
    for table, paths in table_usage.items():
        print(f"{table} ->")
        for path in paths:
            print(f"   {path}")
        print("-" * 40)

# Export results to fixed-width text file
def export_results_to_fixed_width(table_usage, output_file='table_usage_results.txt'):
    try:
        max_table_len = max(len(table) for table in table_usage.keys()) if table_usage else 10
        max_path_len = 0
        for paths in table_usage.values():
            for path in paths:
                if len(path) > max_path_len:
                    max_path_len = len(path)

        with open(output_file, 'w', encoding='utf-8') as f:
            header_table = 'TABLE NAME'.ljust(max_table_len)
            header_path = 'FILE PATH'
            f.write(f"{header_table} | {header_path}\n")
            f.write(f"{'-' * max_table_len} | {'-' * max_path_len}\n")

            for table, paths in table_usage.items():
                for path in paths:
                    f.write(f"{table.ljust(max_table_len)} | {path}\n")
                f.write('-' * (max_table_len + 3 + max_path_len) + '\n')  # separator line

        print(f"✅ Results exported to fixed-width text file: {output_file}")
    except Exception as e:
        print(f"❌ Failed to write fixed-width text file: {e}")

# === MAIN EXECUTION ===
if __name__ == '__main__':
    base_dir = os.getcwd()
    tables_file = os.path.join(base_dir, 'TABLE_NAME111.txt')
    zip_file = os.path.join(base_dir, 'XXSITA_OAF_FILES (2).zip')
    unzip_folder = os.path.join(base_dir, 'unzipped_oaf')

    print("📖 Reading table names...")
    table_names = read_table_names(tables_file)

    if not table_names:
        print("❌ No table names found. Exiting.")
        exit(1)

    print("🧩 Checking if unzip is needed...")
    unzip_file(zip_file, unzip_folder)

    print("🔍 Searching for table usages...")
    results = search_files_for_tables(unzip_folder, table_names)

    print_results(results)

    print("📝 Exporting results to fixed-width text file...")
    export_results_to_fixed_width(results)
