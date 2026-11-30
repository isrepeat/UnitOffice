using System;
using System.Collections.Generic;
using System.Diagnostics;
using Windows.UI.ViewManagement;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Media;

using XamlGrid = Microsoft.UI.Xaml.Controls.Grid;

namespace UDK.WinUI.Layout.Controls.WorkspaceHostParts {
    internal sealed class AutoSizeTransition {
        private readonly XamlGrid grid;
        private readonly bool columns;
        private readonly Stopwatch timer = new();
        private readonly List<(int Track, double From, double To)> tracks = new(2);

        internal AutoSizeTransition(XamlGrid grid, bool columns) {
            this.grid = grid;
            this.columns = columns;
            grid.Unloaded += (_, _) => this.Finish();
        }

        internal void Start(params (Zone Zone, int Track)[] neighbors) {
            this.Finish();
            foreach (var (zone, track) in neighbors) {
                if (zone?.Size.IsAuto == true) {
                    this.tracks.Add((track, this.ActualSize(track), 0));
                    this.SetSize(track, GridLength.Auto);
                }
            }
            if (this.tracks.Count == 0 || !this.grid.IsLoaded || !new UISettings().AnimationsEnabled) {
                this.Stop();
                return;
            }

            // Измеряем обе зоны вместе по правилам Grid до вывода следующего кадра.
            this.grid.UpdateLayout();
            for (int i = 0; i < this.tracks.Count; i++) {
                var (track, from, _) = this.tracks[i];
                this.tracks[i] = (track, from, this.ActualSize(track));
            }
            this.Apply(0);
            this.timer.Restart();
            CompositionTarget.Rendering += this.OnFrame;
        }

        private double ActualSize(int track) => this.columns
            ? this.grid.ColumnDefinitions[track].ActualWidth : this.grid.RowDefinitions[track].ActualHeight;

        private void SetSize(int track, GridLength size) {
            if (this.columns) {
                this.grid.ColumnDefinitions[track].Width = size;
            } else {
                this.grid.RowDefinitions[track].Height = size;
            }
        }

        private void Apply(double progress) {
            foreach (var (track, from, to) in this.tracks) {
                this.SetSize(track, new GridLength(from + (to - from) * progress));
            }
        }

        private void OnFrame(object? sender, object args) {
            double progress = this.timer.Elapsed.TotalMilliseconds / 180;
            if (progress >= 1) {
                this.Finish();
            } else {
                this.Apply(1 - Math.Pow(1 - progress, 3));
            }
        }

        internal void Finish() {
            foreach (var (track, _, _) in this.tracks) {
                this.SetSize(track, GridLength.Auto);
            }
            this.Stop();
        }

        internal void Stop() {
            if (this.timer.IsRunning) {
                CompositionTarget.Rendering -= this.OnFrame;
                this.timer.Reset();
            }
            this.tracks.Clear();
        }
    }
}