import pandas as pd
import matplotlib.pyplot as plt


def get_label(row):
    return f"Lock Free Queue (capacity {int(row['capacity'])})" if row['capacity'] > 0 else "Mutex Queue"


# Load CSV
df = pd.read_csv("build/benchmark_results.csv")

lock_free = df[df['capacity'] != -1]
mutex = df[df['capacity'] == -1]

# -------------------------------
# Graph 1: nP x nC scaling (P=C)
# -------------------------------
thread_counts = sorted(df['num_producers'].unique())
for cap in sorted(df['capacity'].unique()):
    sub = df[(df['capacity'] == cap) & (df['num_producers'] == df['num_consumers'])]
    plt.plot(sub['num_producers'], sub['throughput'], marker='o', label=get_label(sub.iloc[0]))

plt.xlabel("Threads (P=C)")
plt.ylabel("Throughput (ops/sec)")
plt.title("Queue Scaling n Producers x n Consumers (P=C)")
plt.grid(True, ls="--", alpha=0.5)
plt.legend()
plt.show()

# -------------------------------
# Graph 2: Selected combos (example: 4P4C, 4P1C, 1P4C)
# -------------------------------
selected_combos = [(4, 4), (4, 1), (1, 4)]
x_labels = [f"{p}P{c}C" for p, c in selected_combos]

lock_free_vals = []
mutex_vals = []

for p, c in selected_combos:
    lock_free_sub = lock_free[(lock_free['num_producers'] == p) & (lock_free['num_consumers'] == c)]
    mutex_sub = mutex[(mutex['num_producers'] == p) & (mutex['num_consumers'] == c)]
    lock_free_vals.append(lock_free_sub['throughput'].mean() if len(lock_free_sub) > 0 else 0)
    mutex_vals.append(mutex_sub['throughput'].iloc[0] if len(mutex_sub) > 0 else 0)

x = range(len(x_labels))
width = 0.35

plt.bar([i - width/2 for i in x], lock_free_vals, width, label='Lock Free Queue')
plt.bar([i + width/2 for i in x], mutex_vals, width, label='Mutex Queue')

plt.xlabel("Producer/Consumer combination")
plt.ylabel("Throughput (ops/sec)")
plt.title("Queue Performance for Producer/Consumer Heavy Cases")
plt.xticks(x, x_labels)
plt.grid(True, ls="--", alpha=0.5)
plt.legend()
plt.show()
