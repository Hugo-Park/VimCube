# VimCube

![title-screen](demo-images/title-screen.png)

**VimCube** is a lightweight, high-performance TUI 3D concept modeler with FTXUI for developers and power users who favor Vim-style modal editing. Designed specifically for terminal environments, it combines intuitive single-key navigation with a non-destructive procedural pipeline, allowing users to build, manipulate, and export 3D geometries via UNIX-inspired command sequences without relying on a mouse. By leveraging a genetic-code-based sequence pipeline, users can write concise text recipes to procedurally grow and mutate complex 3D shapes in real time. By leveraging CPU-based matrix transformations and rendering wireframes through high-resolution Braille Unicode characters, VimCube delivers a fast and fluid 3D modeling experience directly within your shell.

![puppy-demo](demo-images/puppy-demo.mov)

## Install

### linux-amd64 / darwin-arm64(macOS)
```bash
curl -fsSL https://raw.githubusercontent.com/Hugo-Park/VimCube/main/install.sh | sh
```

## Example Codes

You can copy and paste these gene codes for test.

### Stacked Boxes
```text
c10w0.5zw2x;c10w0.5zw2xr30zm5z;c10w0.5zw2xr60zm10z;c10w0.5zw2xr90zm15z;c10w0.5zw2xr120zm20z;c10w0.5zw2xr150zm25z;
```

### Puppy
```text
p20w0.5zm20zw0.5y;p7m5zm10xw0.5xw0.5ym5ym2z;p7m5zm10xw0.5xw0.5ym-5ym2z;p7m5zm10xw0.5xw0.5ym5ym-20xm2z;p7m5zm10xw0.5xw0.5ym-5ym-20xm2z;p10m25zm15x;p7m30zm15xw0.6xm7y;p7m30zm15xw0.6xm-7y;p7m20zm-20xw0.5zw0.5yr30ym5zw1.5x;
```

### Table and Chair
```text
bubububuc1w8xw5yw0.6zm3.9z[c1w0.6xw0.6yw3.9zm-3.4xm-1.9ym1.95z][c1w0.6xw0.6yw3.9zm-3.4xm1.9ym1.95z][c1w0.6xw0.6yw3.9zm3.4xm-1.9ym1.95z][c1w0.6xw0.6yw3.9zm3.4xm1.9ym1.95z];bububububububuc1w4xw4yw0.5zm3z[c1w0.5xw0.5yw3.1zm-1.6xm-1.6ym1.55z][c1w0.5xw0.5yw3.1zm-1.6xm1.6ym1.55z][c1w0.5xw0.5yw3.1zm1.6xm-1.6ym1.55z][c1w0.5xw0.5yw3.1zm1.6xm1.6ym1.55z][c1w0.4xw0.4yw3.8zm-1.3xm1.65ym4.85z][c1w0.4xw0.4yw3.8zm1.3xm1.65ym4.85z][c1w3.5xw0.3yw1.4zm1.66ym6z]m5y;
```

### Mug
```text
bubdc1w4xw4yw4.6zm2.3z[c1w3.2xw3.2yw4.8zm3.1z][bdc1w2xw0.8yw2.6zm2.67xm2.43z[c1w1.2xw1.2yw1.6zm2.73xm2.41z]];
```

### Car
```text- Car
bububububuc1w9xw4yw1.6zm1.76z[c1w4.6xw3.43yw1.8zm-0.67xm3.11z][p1.05w0.5zr90xr33ym-2.83xm-2.09ym1.07z][p1.14w0.5zr90xr33ym-2.91xm2.03ym1.06z][p1.03w0.5zr90xr2ym2.97xm-2.04ym1.14z][p1.13w0.5zr90xr8ym2.85xm2.09ym1.11z];
```

### Christmas Tree
```text
bububububububububububububuc1w1.14xw1.15yw1.98zm0.93z[p3.72w0.4zr24zm2.75z][p2.88w0.4zr27zm4.55z][p2.09w0.4zr27zm6.04z][p1.36w0.4zr38zm7.26z][c1w1.66xw0.4yw1.73zm8.13z][c1w1.71xw0.37yw1.74zr44ym8.14z][p0.42m2.79xm2.35ym2.39z][p0.42m-3.37xm-1.21ym2.27z][p0.42m-1.42xm2.49ym4.25z][p0.42m1.45xm-2.49ym4.36z][p0.42m1.93xm0.73ym5.88z][p0.42m-1.85xm-1.08ym5.9z][p0.42m-0.41xm1.24ym7.19z];
```

### Snowman
```text
bubububup2.4m2.2z[p1.7r7zm5.4z][p1.15r13zm7.7z][c1w2.4xw2.4yw0.3zm8.55z][c1w1.5xw1.5yw1.5zm9.3z];
```
