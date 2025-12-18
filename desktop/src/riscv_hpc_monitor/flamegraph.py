"""
Flame graph generator for performance bottleneck visualization
"""

import plotly.graph_objects as go
from collections import defaultdict
from typing import Dict, List, Tuple
import numpy as np


class BottleneckAnalyzer:
    """Analyze performance data to identify bottlenecks"""

    def __init__(self):
        """Initialize bottleneck analyzer"""
        self.bottleneck_categories = {
            'instruction_fetch': [],
            'data_cache': [],
            'branch_prediction': [],
            'load_stalls': [],
            'execution': [],
            'memory': []
        }

    def analyze(self, metrics: Dict) -> Dict[str, float]:
        """
        Analyze metrics and categorize performance bottlenecks

        Returns dictionary with percentage of cycles attributed to each category
        """
        cycles_delta = metrics.get('cycles_delta', 1)
        if cycles_delta == 0:
            cycles_delta = 1

        bottlenecks = {}

        # I-cache misses (assume ~100 cycle penalty)
        icache_miss_rate = metrics.get('l1_icache_miss_rate', 0)
        inst_delta = metrics.get('instructions_delta', 0)
        icache_cycles = (icache_miss_rate / 100.0) * inst_delta * 100
        bottlenecks['instruction_fetch'] = min((icache_cycles / cycles_delta) * 100, 100)

        # D-cache stalls
        dcache_stall_rate = metrics.get('dcache_stall_rate', 0)
        bottlenecks['data_cache'] = min(dcache_stall_rate, 100)

        # Branch mispredictions (assume ~10 cycle penalty)
        branch_miss_rate = metrics.get('branch_miss_rate', 0)
        bottlenecks['branch_prediction'] = min(branch_miss_rate * 0.5, 100)  # Scaled impact

        # Load stalls
        load_stall_rate = metrics.get('load_stall_rate', 0)
        bottlenecks['load_stalls'] = min(load_stall_rate, 100)

        # Execution efficiency (based on IPC)
        ipc = metrics.get('ipc', 0)
        execution_efficiency = (ipc / 2.0) * 100  # Assume ideal IPC of 2.0
        bottlenecks['execution'] = max(100 - execution_efficiency, 0)

        # Memory subsystem (combined cache and load metrics)
        bottlenecks['memory'] = min(
            (bottlenecks['data_cache'] + bottlenecks['load_stalls']) / 2,
            100
        )

        return bottlenecks

    def add_sample(self, metrics: Dict):
        """Add metrics sample for historical analysis"""
        bottlenecks = self.analyze(metrics)

        for category, value in bottlenecks.items():
            self.bottleneck_categories[category].append(value)

            # Keep only recent data
            if len(self.bottleneck_categories[category]) > 500:
                self.bottleneck_categories[category].pop(0)

    def get_average_bottlenecks(self) -> Dict[str, float]:
        """Get time-averaged bottlenecks"""
        averages = {}
        for category, values in self.bottleneck_categories.items():
            if values:
                averages[category] = np.mean(values)
            else:
                averages[category] = 0.0
        return averages


class FlameGraphGenerator:
    """Generate flame graphs for performance visualization"""

    def __init__(self):
        """Initialize flame graph generator"""
        self.analyzer = BottleneckAnalyzer()

    def create_flame_graph(self, bottlenecks: Dict[str, float]) -> go.Figure:
        """
        Create interactive flame graph showing performance bottlenecks

        Args:
            bottlenecks: Dictionary of bottleneck categories and their impact percentages

        Returns:
            Plotly figure object
        """
        # Build hierarchical structure for flame graph
        labels = ['Total Cycles']
        parents = ['']
        values = [100.0]
        colors = []

        # Color scheme for different bottleneck types
        color_map = {
            'instruction_fetch': '#FF6B6B',    # Red
            'data_cache': '#FFA500',           # Orange
            'branch_prediction': '#FFD93D',    # Yellow
            'load_stalls': '#6BCB77',          # Green
            'execution': '#4D96FF',            # Blue
            'memory': '#9D4EDD'                # Purple
        }

        # Sort bottlenecks by impact
        sorted_bottlenecks = sorted(bottlenecks.items(), key=lambda x: x[1], reverse=True)

        for category, impact in sorted_bottlenecks:
            if impact > 0.1:  # Only show significant bottlenecks
                label = category.replace('_', ' ').title()
                labels.append(label)
                parents.append('Total Cycles')
                values.append(impact)
                colors.append(color_map.get(category, '#CCCCCC'))

        # Create sunburst chart (modern alternative to flame graphs)
        fig = go.Figure(go.Sunburst(
            labels=labels,
            parents=parents,
            values=values,
            branchvalues='total',
            marker=dict(
                colors=colors,
                line=dict(color='white', width=2)
            ),
            hovertemplate='<b>%{label}</b><br>Impact: %{value:.1f}%<extra></extra>'
        ))

        fig.update_layout(
            title='Performance Bottleneck Analysis',
            width=800,
            height=600,
            margin=dict(t=50, l=0, r=0, b=0)
        )

        return fig

    def create_waterfall_chart(self, bottlenecks: Dict[str, float]) -> go.Figure:
        """
        Create waterfall chart showing cumulative performance impact

        Args:
            bottlenecks: Dictionary of bottleneck categories and their impact

        Returns:
            Plotly figure object
        """
        sorted_bottlenecks = sorted(bottlenecks.items(), key=lambda x: x[1], reverse=True)

        categories = [cat.replace('_', ' ').title() for cat, _ in sorted_bottlenecks]
        values = [val for _, val in sorted_bottlenecks]

        # Create waterfall chart
        fig = go.Figure(go.Waterfall(
            name='Bottlenecks',
            orientation='v',
            measure=['relative'] * len(categories),
            x=categories,
            y=values,
            connector={'line': {'color': 'rgb(63, 63, 63)'}},
            decreasing={'marker': {'color': '#FF6B6B'}},
            increasing={'marker': {'color': '#6BCB77'}},
            totals={'marker': {'color': '#4D96FF'}}
        ))

        fig.update_layout(
            title='Cumulative Performance Impact',
            xaxis_title='Bottleneck Category',
            yaxis_title='Impact (%)',
            showlegend=False,
            height=500,
            width=1000
        )

        return fig

    def create_bottleneck_bars(self, bottlenecks: Dict[str, float]) -> go.Figure:
        """
        Create horizontal bar chart of bottlenecks

        Args:
            bottlenecks: Dictionary of bottleneck categories and their impact

        Returns:
            Plotly figure object
        """
        sorted_bottlenecks = sorted(bottlenecks.items(), key=lambda x: x[1])

        categories = [cat.replace('_', ' ').title() for cat, _ in sorted_bottlenecks]
        values = [val for _, val in sorted_bottlenecks]

        colors = ['#FF6B6B' if v > 50 else '#FFA500' if v > 25 else '#6BCB77' for v in values]

        fig = go.Figure(go.Bar(
            x=values,
            y=categories,
            orientation='h',
            marker=dict(
                color=colors,
                line=dict(color='white', width=1)
            ),
            text=[f'{v:.1f}%' for v in values],
            textposition='auto',
            hovertemplate='%{y}<br>Impact: %{x:.1f}%<extra></extra>'
        ))

        fig.update_layout(
            title='Performance Bottleneck Breakdown',
            xaxis_title='Impact (%)',
            yaxis_title='',
            height=400,
            width=800,
            showlegend=False
        )

        fig.update_xaxes(range=[0, 100])

        return fig

    def save_all_visualizations(self, bottlenecks: Dict[str, float], prefix: str = 'bottleneck'):
        """
        Save all visualization types to HTML files

        Args:
            bottlenecks: Dictionary of bottleneck categories
            prefix: Filename prefix
        """
        # Flame graph (sunburst)
        flame_fig = self.create_flame_graph(bottlenecks)
        flame_fig.write_html(f'{prefix}_flamegraph.html')

        # Waterfall chart
        waterfall_fig = self.create_waterfall_chart(bottlenecks)
        waterfall_fig.write_html(f'{prefix}_waterfall.html')

        # Bar chart
        bar_fig = self.create_bottleneck_bars(bottlenecks)
        bar_fig.write_html(f'{prefix}_bars.html')
