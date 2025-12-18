"""
Real-time performance visualization
"""

import numpy as np
import matplotlib.pyplot as plt
from matplotlib.animation import FuncAnimation
from matplotlib.figure import Figure
from collections import deque
from typing import Dict, Optional
import plotly.graph_objects as go
from plotly.subplots import make_subplots


class PerformanceVisualizer:
    """Real-time performance visualization with matplotlib"""

    def __init__(self, history_size: int = 500):
        """
        Initialize visualizer

        Args:
            history_size: Number of samples to keep in history
        """
        self.history_size = history_size

        # Data buffers
        self.timestamps = deque(maxlen=history_size)
        self.ipc = deque(maxlen=history_size)
        self.icache_miss_rate = deque(maxlen=history_size)
        self.dcache_miss_rate = deque(maxlen=history_size)
        self.branch_miss_rate = deque(maxlen=history_size)
        self.load_stall_rate = deque(maxlen=history_size)
        self.dcache_stall_rate = deque(maxlen=history_size)

        # Counter data
        self.cycles = deque(maxlen=history_size)
        self.instructions = deque(maxlen=history_size)
        self.branches = deque(maxlen=history_size)
        self.loads = deque(maxlen=history_size)
        self.stores = deque(maxlen=history_size)

        # Setup figure
        self.fig = None
        self.axes = None
        self._setup_figure()

    def _setup_figure(self):
        """Setup matplotlib figure"""
        self.fig, self.axes = plt.subplots(3, 2, figsize=(15, 10))
        self.fig.suptitle('RISC-V Hardware Performance Monitor', fontsize=16, fontweight='bold')

        # Configure subplots
        self.axes[0, 0].set_title('Instructions Per Cycle (IPC)')
        self.axes[0, 0].set_ylabel('IPC')
        self.axes[0, 0].grid(True, alpha=0.3)

        self.axes[0, 1].set_title('Cache Miss Rates')
        self.axes[0, 1].set_ylabel('Miss Rate (%)')
        self.axes[0, 1].grid(True, alpha=0.3)

        self.axes[1, 0].set_title('Branch Prediction Accuracy')
        self.axes[1, 0].set_ylabel('Miss Rate (%)')
        self.axes[1, 0].grid(True, alpha=0.3)

        self.axes[1, 1].set_title('Pipeline Stalls')
        self.axes[1, 1].set_ylabel('Stall Rate (%)')
        self.axes[1, 1].grid(True, alpha=0.3)

        self.axes[2, 0].set_title('Instruction Throughput')
        self.axes[2, 0].set_ylabel('Instructions/sec')
        self.axes[2, 0].grid(True, alpha=0.3)

        self.axes[2, 1].set_title('Memory Operations')
        self.axes[2, 1].set_ylabel('Operations/sec')
        self.axes[2, 1].grid(True, alpha=0.3)

        plt.tight_layout()

    def add_metrics(self, metrics: Dict):
        """Add metrics data point"""
        timestamp = metrics.get('timestamp_ms', 0) / 1000.0  # Convert to seconds

        self.timestamps.append(timestamp)
        self.ipc.append(metrics.get('ipc', 0))
        self.icache_miss_rate.append(metrics.get('l1_icache_miss_rate', 0))
        self.dcache_miss_rate.append(metrics.get('l1_dcache_miss_rate', 0))
        self.branch_miss_rate.append(metrics.get('branch_miss_rate', 0))
        self.load_stall_rate.append(metrics.get('load_stall_rate', 0))
        self.dcache_stall_rate.append(metrics.get('dcache_stall_rate', 0))

    def add_perf_data(self, perf_data: Dict):
        """Add performance counter data point"""
        self.cycles.append(perf_data.get('cycles', 0))
        self.instructions.append(perf_data.get('instructions', 0))
        self.branches.append(perf_data.get('branches', 0))
        self.loads.append(perf_data.get('loads', 0))
        self.stores.append(perf_data.get('stores', 0))

    def update_plot(self):
        """Update all plots"""
        if len(self.timestamps) == 0:
            return

        times = list(self.timestamps)

        # Clear all axes
        for ax in self.axes.flat:
            ax.clear()

        # IPC plot
        self.axes[0, 0].plot(times, list(self.ipc), 'b-', linewidth=2, label='IPC')
        self.axes[0, 0].axhline(y=1.0, color='r', linestyle='--', alpha=0.5, label='Ideal (1.0)')
        self.axes[0, 0].set_title('Instructions Per Cycle (IPC)')
        self.axes[0, 0].set_ylabel('IPC')
        self.axes[0, 0].set_xlabel('Time (s)')
        self.axes[0, 0].grid(True, alpha=0.3)
        self.axes[0, 0].legend()
        self.axes[0, 0].set_ylim(0, 2)

        # Cache miss rates
        self.axes[0, 1].plot(times, list(self.icache_miss_rate), 'g-', linewidth=2, label='I-Cache')
        self.axes[0, 1].plot(times, list(self.dcache_miss_rate), 'orange', linewidth=2, label='D-Cache')
        self.axes[0, 1].set_title('Cache Miss Rates')
        self.axes[0, 1].set_ylabel('Miss Rate (%)')
        self.axes[0, 1].set_xlabel('Time (s)')
        self.axes[0, 1].grid(True, alpha=0.3)
        self.axes[0, 1].legend()

        # Branch prediction
        self.axes[1, 0].plot(times, list(self.branch_miss_rate), 'r-', linewidth=2)
        self.axes[1, 0].set_title('Branch Misprediction Rate')
        self.axes[1, 0].set_ylabel('Miss Rate (%)')
        self.axes[1, 0].set_xlabel('Time (s)')
        self.axes[1, 0].grid(True, alpha=0.3)

        # Pipeline stalls
        self.axes[1, 1].plot(times, list(self.load_stall_rate), 'purple', linewidth=2, label='Load Stalls')
        self.axes[1, 1].plot(times, list(self.dcache_stall_rate), 'brown', linewidth=2, label='Cache Stalls')
        self.axes[1, 1].set_title('Pipeline Stalls')
        self.axes[1, 1].set_ylabel('Stall Rate (%)')
        self.axes[1, 1].set_xlabel('Time (s)')
        self.axes[1, 1].grid(True, alpha=0.3)
        self.axes[1, 1].legend()

        # Instruction throughput
        if len(self.instructions) > 1:
            inst_rates = np.diff(list(self.instructions))
            time_diffs = np.diff(times)
            inst_per_sec = inst_rates / np.maximum(time_diffs, 0.001)
            self.axes[2, 0].plot(times[1:], inst_per_sec, 'b-', linewidth=2)
        self.axes[2, 0].set_title('Instruction Throughput')
        self.axes[2, 0].set_ylabel('Instructions/sec')
        self.axes[2, 0].set_xlabel('Time (s)')
        self.axes[2, 0].grid(True, alpha=0.3)

        # Memory operations
        if len(self.loads) > 1:
            load_rates = np.diff(list(self.loads))
            store_rates = np.diff(list(self.stores))
            time_diffs = np.diff(times)
            loads_per_sec = load_rates / np.maximum(time_diffs, 0.001)
            stores_per_sec = store_rates / np.maximum(time_diffs, 0.001)
            self.axes[2, 1].plot(times[1:], loads_per_sec, 'g-', linewidth=2, label='Loads')
            self.axes[2, 1].plot(times[1:], stores_per_sec, 'r-', linewidth=2, label='Stores')
        self.axes[2, 1].set_title('Memory Operations')
        self.axes[2, 1].set_ylabel('Operations/sec')
        self.axes[2, 1].set_xlabel('Time (s)')
        self.axes[2, 1].grid(True, alpha=0.3)
        self.axes[2, 1].legend()

        plt.tight_layout()
        self.fig.canvas.draw()
        self.fig.canvas.flush_events()

    def show(self):
        """Show figure"""
        plt.ion()
        plt.show()

    def save_figure(self, filename: str):
        """Save current figure to file"""
        self.fig.savefig(filename, dpi=150, bbox_inches='tight')


class HeatmapVisualizer:
    """Performance heatmap visualizer using plotly"""

    def __init__(self):
        """Initialize heatmap visualizer"""
        self.perf_matrix = []
        self.timestamps = []
        self.event_names = [
            'IPC',
            'I-Cache Miss %',
            'D-Cache Miss %',
            'Branch Miss %',
            'Load Stalls %',
            'Cache Stalls %'
        ]

    def add_data(self, metrics: Dict):
        """Add metrics data point"""
        data_point = [
            metrics.get('ipc', 0),
            metrics.get('l1_icache_miss_rate', 0),
            metrics.get('l1_dcache_miss_rate', 0),
            metrics.get('branch_miss_rate', 0),
            metrics.get('load_stall_rate', 0),
            metrics.get('dcache_stall_rate', 0)
        ]

        self.perf_matrix.append(data_point)
        self.timestamps.append(metrics.get('timestamp_ms', 0) / 1000.0)

        # Keep only recent data
        if len(self.perf_matrix) > 500:
            self.perf_matrix.pop(0)
            self.timestamps.pop(0)

    def create_heatmap(self) -> go.Figure:
        """Create interactive heatmap figure"""
        if not self.perf_matrix:
            return None

        # Transpose for correct orientation
        matrix = np.array(self.perf_matrix).T

        # Normalize each row for better visualization
        matrix_norm = np.zeros_like(matrix)
        for i in range(matrix.shape[0]):
            row_max = np.max(matrix[i])
            if row_max > 0:
                matrix_norm[i] = matrix[i] / row_max

        fig = go.Figure(data=go.Heatmap(
            z=matrix_norm,
            x=self.timestamps,
            y=self.event_names,
            colorscale='RdYlGn_r',
            hoverongaps=False,
            hovertemplate='Time: %{x:.2f}s<br>Metric: %{y}<br>Normalized: %{z:.3f}<extra></extra>'
        ))

        fig.update_layout(
            title='Performance Metrics Heatmap',
            xaxis_title='Time (s)',
            yaxis_title='Metric',
            height=500,
            width=1200
        )

        return fig

    def save_html(self, filename: str):
        """Save heatmap to HTML file"""
        fig = self.create_heatmap()
        if fig:
            fig.write_html(filename)
