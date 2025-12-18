#!/usr/bin/env python3
"""
RISC-V Hardware Performance Counter Monitor - Main Application
"""

import argparse
import sys
import time
from rich.console import Console
from rich.table import Table
from rich.live import Live
from rich.layout import Layout
from rich.panel import Panel
from rich.progress import Progress, SpinnerColumn, TextColumn
from .serial_reader import SerialReader
from .visualizer import PerformanceVisualizer, HeatmapVisualizer
from .flamegraph import FlameGraphGenerator, BottleneckAnalyzer


console = Console()


class HPCMonitor:
    """Main HPC Monitor application"""

    def __init__(self, port: str, baudrate: int = 115200, gui: bool = False):
        """
        Initialize HPC Monitor

        Args:
            port: Serial port device
            baudrate: Serial baud rate
            gui: Enable GUI mode
        """
        self.port = port
        self.baudrate = baudrate
        self.gui = gui

        self.serial_reader = None
        self.visualizer = None
        self.heatmap_viz = None
        self.flamegraph_gen = None
        self.bottleneck_analyzer = None

        self.last_metrics = None
        self.last_perf_data = None
        self.message_count = 0
        self.start_time = time.time()

    def initialize(self) -> bool:
        """Initialize all components"""
        console.print("[bold blue]Initializing RISC-V HPC Monitor...[/bold blue]")

        # Initialize serial reader
        self.serial_reader = SerialReader(
            port=self.port,
            baudrate=self.baudrate,
            callback=self._message_callback
        )

        if not self.serial_reader.connect():
            console.print(f"[bold red]Failed to connect to {self.port}[/bold red]")
            return False

        console.print(f"[green]Connected to {self.port} at {self.baudrate} baud[/green]")

        # Initialize visualizers
        if self.gui:
            self.visualizer = PerformanceVisualizer()
            self.visualizer.show()

        self.heatmap_viz = HeatmapVisualizer()
        self.flamegraph_gen = FlameGraphGenerator()
        self.bottleneck_analyzer = BottleneckAnalyzer()

        return True

    def _message_callback(self, message: dict):
        """Callback for received messages"""
        self.message_count += 1

        msg_type = message.get('type')

        if msg_type == 'metrics':
            self.last_metrics = message['data'].__dict__
            if self.gui and self.visualizer:
                self.visualizer.add_metrics(self.last_metrics)

            if self.heatmap_viz:
                self.heatmap_viz.add_data(self.last_metrics)

            if self.bottleneck_analyzer:
                self.bottleneck_analyzer.add_sample(self.last_metrics)

        elif msg_type == 'perf_data':
            self.last_perf_data = message['data'].__dict__
            if self.gui and self.visualizer:
                self.visualizer.add_perf_data(self.last_perf_data)

    def run_terminal(self):
        """Run in terminal mode with rich display"""
        console.print("[bold green]Starting monitoring in terminal mode...[/bold green]")
        console.print("Press Ctrl+C to stop and save data\n")

        self.serial_reader.start()

        try:
            with Live(self._generate_display(), refresh_per_second=4, console=console) as live:
                while True:
                    time.sleep(0.25)
                    live.update(self._generate_display())

        except KeyboardInterrupt:
            console.print("\n[yellow]Stopping monitor...[/yellow]")
            self._save_data()

    def run_gui(self):
        """Run in GUI mode with matplotlib"""
        console.print("[bold green]Starting monitoring in GUI mode...[/bold green]")
        console.print("Close the window or press Ctrl+C to stop\n")

        self.serial_reader.start()

        try:
            while True:
                time.sleep(0.1)
                if self.visualizer:
                    self.visualizer.update_plot()

        except KeyboardInterrupt:
            console.print("\n[yellow]Stopping monitor...[/yellow]")
            self._save_data()

    def _generate_display(self) -> Layout:
        """Generate rich display layout"""
        layout = Layout()
        layout.split_column(
            Layout(name="header", size=3),
            Layout(name="metrics", size=12),
            Layout(name="bottlenecks", size=10),
            Layout(name="footer", size=3)
        )

        # Header
        uptime = time.time() - self.start_time
        layout["header"].update(
            Panel(
                f"[bold cyan]RISC-V Hardware Performance Monitor[/bold cyan] | "
                f"Port: {self.port} | "
                f"Messages: {self.message_count} | "
                f"Uptime: {uptime:.1f}s",
                style="bold white on blue"
            )
        )

        # Metrics table
        if self.last_metrics:
            metrics_table = Table(title="Performance Metrics", show_header=True)
            metrics_table.add_column("Metric", style="cyan")
            metrics_table.add_column("Value", style="green")
            metrics_table.add_column("Status", style="yellow")

            ipc = self.last_metrics.get('ipc', 0)
            ipc_status = "Excellent" if ipc > 1.5 else "Good" if ipc > 1.0 else "Fair" if ipc > 0.5 else "Poor"
            metrics_table.add_row("IPC", f"{ipc:.3f}", ipc_status)

            icache = self.last_metrics.get('l1_icache_miss_rate', 0)
            icache_status = "Good" if icache < 1.0 else "Fair" if icache < 5.0 else "Poor"
            metrics_table.add_row("I-Cache Miss Rate", f"{icache:.2f}%", icache_status)

            dcache = self.last_metrics.get('l1_dcache_miss_rate', 0)
            dcache_status = "Good" if dcache < 5.0 else "Fair" if dcache < 15.0 else "Poor"
            metrics_table.add_row("D-Cache Miss Rate", f"{dcache:.2f}%", dcache_status)

            branch = self.last_metrics.get('branch_miss_rate', 0)
            branch_status = "Good" if branch < 5.0 else "Fair" if branch < 15.0 else "Poor"
            metrics_table.add_row("Branch Miss Rate", f"{branch:.2f}%", branch_status)

            load_stall = self.last_metrics.get('load_stall_rate', 0)
            load_status = "Good" if load_stall < 10.0 else "Fair" if load_stall < 25.0 else "Poor"
            metrics_table.add_row("Load Stall Rate", f"{load_stall:.2f}%", load_status)

            cache_stall = self.last_metrics.get('dcache_stall_rate', 0)
            cache_status = "Good" if cache_stall < 10.0 else "Fair" if cache_stall < 25.0 else "Poor"
            metrics_table.add_row("Cache Stall Rate", f"{cache_stall:.2f}%", cache_status)

            layout["metrics"].update(Panel(metrics_table))
        else:
            layout["metrics"].update(Panel("[yellow]Waiting for data...[/yellow]"))

        # Bottlenecks
        if self.last_metrics:
            bottlenecks = self.bottleneck_analyzer.analyze(self.last_metrics)
            bottleneck_table = Table(title="Performance Bottlenecks", show_header=True)
            bottleneck_table.add_column("Category", style="cyan")
            bottleneck_table.add_column("Impact", style="red")

            sorted_bottlenecks = sorted(bottlenecks.items(), key=lambda x: x[1], reverse=True)
            for category, impact in sorted_bottlenecks[:6]:
                if impact > 0.1:
                    bar_length = int(impact / 5)
                    bar = "█" * bar_length
                    bottleneck_table.add_row(
                        category.replace('_', ' ').title(),
                        f"{bar} {impact:.1f}%"
                    )

            layout["bottlenecks"].update(Panel(bottleneck_table))
        else:
            layout["bottlenecks"].update(Panel("[yellow]Waiting for bottleneck analysis...[/yellow]"))

        # Footer
        layout["footer"].update(
            Panel("[dim]Press Ctrl+C to stop and save visualizations[/dim]", style="dim")
        )

        return layout

    def _save_data(self):
        """Save collected data and visualizations"""
        console.print("\n[bold cyan]Saving visualizations...[/bold cyan]")

        timestamp = time.strftime("%Y%m%d_%H%M%S")

        # Save heatmap
        if self.heatmap_viz:
            filename = f"heatmap_{timestamp}.html"
            self.heatmap_viz.save_html(filename)
            console.print(f"[green]Saved heatmap to {filename}[/green]")

        # Save flame graphs
        if self.bottleneck_analyzer:
            avg_bottlenecks = self.bottleneck_analyzer.get_average_bottlenecks()
            if self.flamegraph_gen:
                self.flamegraph_gen.save_all_visualizations(avg_bottlenecks, f"analysis_{timestamp}")
                console.print(f"[green]Saved bottleneck analysis to analysis_{timestamp}_*.html[/green]")

        # Save matplotlib figure
        if self.gui and self.visualizer:
            filename = f"performance_{timestamp}.png"
            self.visualizer.save_figure(filename)
            console.print(f"[green]Saved performance plots to {filename}[/green]")

        console.print("[bold green]All visualizations saved successfully![/bold green]")

    def cleanup(self):
        """Cleanup resources"""
        if self.serial_reader:
            self.serial_reader.disconnect()


def main():
    """Main entry point"""
    parser = argparse.ArgumentParser(
        description='RISC-V Hardware Performance Counter Monitor',
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  # Terminal mode with auto-detected port
  riscv-hpc-monitor --port /dev/ttyUSB0

  # GUI mode with custom baud rate
  riscv-hpc-monitor --port /dev/ttyUSB0 --gui --baudrate 230400

  # List available serial ports
  riscv-hpc-monitor --list-ports
        """
    )

    parser.add_argument('--port', '-p', type=str, help='Serial port device')
    parser.add_argument('--baudrate', '-b', type=int, default=115200, help='Baud rate (default: 115200)')
    parser.add_argument('--gui', '-g', action='store_true', help='Enable GUI mode with matplotlib')
    parser.add_argument('--list-ports', '-l', action='store_true', help='List available serial ports')

    args = parser.parse_args()

    # List ports
    if args.list_ports:
        console.print("[bold cyan]Available serial ports:[/bold cyan]")
        ports = SerialReader.list_ports()
        if ports:
            for port in ports:
                console.print(f"  [green]{port}[/green]")
        else:
            console.print("  [yellow]No serial ports found[/yellow]")
        sys.exit(0)

    # Validate port
    if not args.port:
        console.print("[bold red]Error: --port is required[/bold red]")
        console.print("Use --list-ports to see available ports")
        sys.exit(1)

    # Create and run monitor
    monitor = HPCMonitor(port=args.port, baudrate=args.baudrate, gui=args.gui)

    if not monitor.initialize():
        sys.exit(1)

    try:
        if args.gui:
            monitor.run_gui()
        else:
            monitor.run_terminal()
    finally:
        monitor.cleanup()


if __name__ == '__main__':
    main()
