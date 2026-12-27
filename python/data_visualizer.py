from pathlib import Path

import pandas as pd
import matplotlib.pyplot as plt
import seaborn as sns

dir_path = Path("logs/2026-12-25_14-09-39")

# Find only .csv files in the main folder
csv_files = [item for item in dir_path.glob('*.csv') if item.is_file()]

data_frames = []

identifier = 0

for path in csv_files :

  name = f"Test {identifier}"

  identifier += 1

  df = pd.read_csv(path)

  df["Test"] = name
  data_frames.append(df)

if data_frames :

  combined = pd.concat(data_frames, ignore_index=True)
  
  sns.set_theme(style="darkgrid")

  plt.figure(figsize=(10,6))

  combined["total_lines"] = \
    combined["single_clears"] + \
    combined["double_clears"] * 2 + \
    combined["triple_clears"] * 3 + \
    combined["tetris_clears"] * 4 

  combined["total_lines_smooth"] = combined["total_lines"].rolling(window=50, center=True).mean()

  sns.lineplot(data=combined, 
               x="steps", 
               y="rewards", 
               hue="Test"
              )
  

  plt.title("Rweards")
  plt.xticks(rotation=45)
  plt.tight_layout()
  figures_dir = Path(__file__).resolve().parents[1] / "docs" / "figures"
  figures_dir.mkdir(parents=True, exist_ok=True)
  output_path = figures_dir / "rewards.png"
  plt.savefig(output_path, dpi=300, bbox_inches="tight")
  print(f"Figure saved to {output_path}")
  plt.show()

else :
  print("No dataframes")