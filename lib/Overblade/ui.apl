$mode ascii

/ ============================================================================
/ OverBlade UI & Generic IDE Importer in A+
/ Registers syntax definitions, file extensions, and build tasks for IDEs
/ ============================================================================

/ 1. Core IDE Registry State (Slot-filler association list)
ide_registry := ()

/ 2. Helper: Construct a standardized IDE Extension Profile
make_ide_profile{ide_name; ext; syntax_file; build_cmd; ui_theme}:
{
  (`ide; ide_name;
   `extension; ext;
   `syntax; syntax_file;
   `builder; build_cmd;
   `theme; ui_theme;
   `status; `loaded)
}

/ 3. Core Importer: Import or update any IDE config into the active registry
import_ide{profile}:
{
  target_ide := `ide ? profile;
  existing_keys := 0 # ide_registry;
  idx := existing_keys iota <target_ide;

  if (idx < #existing_keys) {
    / Update existing IDE entry in-place
    ide_registry[idx; 1] := profile;
    sys.stdout < 'Updated IDE integration: ' , target_ide , '\n';
  } else {
    / Append new IDE entry as a [key, profile] row
    new_row := 1 2 rho (<target_ide), (<profile);
    ide_registry := ide_registry , new_row;
    sys.stdout < 'Imported IDE integration: ' , target_ide , '\n';
  };
  1
}

/ 4. Batch Importer: Load multiple IDEs from a nested matrix of definitions
import_ide_batch{config_matrix}:
{
  n := 0 # config_matrix;
  i := 0;
  while (i < n) {
    row := config_matrix[i;];
    prof := make_ide_profile{row[0]; row[1]; row[2]; row[3]; row[4]};
    import_ide{prof};
    i := i + 1;
  };
  n
}

/ 5. Query Helper: Retrieve active configuration for a specific IDE
get_ide_config{ide_name}:
{
  keys := 0 # ide_registry;
  idx := keys iota <ide_name;
  if (idx < #keys) {
    ide_registry[idx; 1]
  } else {
    `not_found
  }
}

/ ============================================================================
/ Example Execution: Importing OverBlade UI & Sublime Text
/ ============================================================================

overblade_ui_cfg := (
  'OverBlade UI';
  '.obl';
  'OverBlade.sublime-syntax';
  'python3 overblade.py';
  'hideoOS-dark'
)

sublime_cfg := (
  'Sublime Text';
  '.obl';
  'Packages/OverBlade/OverBlade.sublime-syntax';
  'make build-happ';
  'Monokai'
)

/ Combine into a 2x5 configuration matrix and batch import
ide_configs := 2 5 rho overblade_ui_cfg , sublime_cfg
import_ide_batch{ide_configs}

/ Verify OverBlade UI registration
active_ob := get_ide_config{'OverBlade UI'}
sys.stdout < 'Active Extension: ' , (`extension ? active_ob) , '\n'
