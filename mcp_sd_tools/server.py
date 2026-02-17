#!/usr/bin/env python3
"""
MCP Server para gestionar archivos de la SD card del DFPlayer Mini.
Permite listar, re-encodear y copiar archivos MP3 directamente.
"""

import subprocess
import os
import glob
from mcp.server.fastmcp import FastMCP

mcp = FastMCP("DFPlayer SD Tools")


@mcp.tool()
def find_sd_card() -> str:
    """Busca volúmenes externos montados en macOS (SD cards, USB drives)."""
    volumes = glob.glob("/Volumes/*")
    external = [v for v in volumes if os.path.basename(v) not in ("Macintosh HD",)]
    if not external:
        return "No se encontraron volúmenes externos. ¿Está la SD insertada?"
    result = []
    for v in external:
        files = os.listdir(v)
        result.append(f"{v}/ ({len(files)} archivos/carpetas)")
    return "\n".join(result)


@mcp.tool()
def list_sd_files(path: str) -> str:
    """
    Lista todos los archivos en una ruta dada (incluyendo subdirectorios).
    Usar con la ruta del volumen, ej: /Volumes/SDCARD
    """
    if not os.path.exists(path):
        return f"Ruta no encontrada: {path}"
    result = subprocess.run(
        ["find", path, "-type", "f", "-not", "-path", "*/.Spotlight*",
         "-not", "-path", "*/.fseventsd*", "-not", "-name", ".DS_Store"],
        capture_output=True, text=True
    )
    if result.stdout.strip():
        return result.stdout.strip()
    return f"No se encontraron archivos en {path}"


@mcp.tool()
def get_audio_info(file_path: str) -> str:
    """Muestra información técnica de un archivo MP3 usando ffprobe."""
    if not os.path.exists(file_path):
        return f"Archivo no encontrado: {file_path}"
    result = subprocess.run(
        ["ffprobe", "-v", "quiet", "-print_format", "json",
         "-show_format", "-show_streams", file_path],
        capture_output=True, text=True
    )
    if result.returncode != 0:
        return f"Error: {result.stderr}"
    return result.stdout


@mcp.tool()
def reencode_for_dfplayer(input_path: str, output_path: str) -> str:
    """
    Re-encodea un MP3 con configuración compatible con DFPlayer Mini:
    - 32kbps CBR, 22050Hz, mono, sin tags ID3v2
    """
    if not os.path.exists(input_path):
        return f"Archivo de entrada no encontrado: {input_path}"

    # Crear directorio de salida si no existe
    out_dir = os.path.dirname(output_path)
    if out_dir and not os.path.exists(out_dir):
        os.makedirs(out_dir)

    cmd = [
        "ffmpeg", "-y",
        "-i", input_path,
        "-codec:a", "libmp3lame",
        "-b:a", "32k",
        "-ar", "22050",
        "-ac", "1",
        "-id3v2_version", "0",
        "-write_xing", "0",
        output_path
    ]
    result = subprocess.run(cmd, capture_output=True, text=True)
    if result.returncode == 0:
        size = os.path.getsize(output_path)
        return f"Éxito: {output_path} ({size} bytes)"
    return f"Error ffmpeg:\n{result.stderr[-500:]}"


@mcp.tool()
def copy_to_sd(source: str, destination: str) -> str:
    """
    Copia un archivo a la SD card.
    Ejemplo: copy_to_sd('/tmp/0002.mp3', '/Volumes/SDCARD/0002.mp3')
    """
    if not os.path.exists(source):
        return f"Archivo fuente no encontrado: {source}"

    dest_dir = os.path.dirname(destination)
    if dest_dir and not os.path.exists(dest_dir):
        os.makedirs(dest_dir)

    result = subprocess.run(["cp", source, destination], capture_output=True, text=True)
    if result.returncode == 0:
        size = os.path.getsize(destination)
        return f"Copiado: {source} → {destination} ({size} bytes)"
    return f"Error: {result.stderr}"


@mcp.tool()
def delete_file(file_path: str) -> str:
    """Elimina un archivo de la SD card."""
    if not os.path.exists(file_path):
        return f"Archivo no encontrado: {file_path}"
    if not file_path.startswith("/Volumes/") and not file_path.startswith("/tmp/"):
        return "Solo se pueden eliminar archivos en /Volumes/ o /tmp/ por seguridad"
    os.remove(file_path)
    return f"Eliminado: {file_path}"


@mcp.tool()
def eject_sd(volume_path: str) -> str:
    """Expulsa de forma segura un volumen montado. Ej: /Volumes/SDCARD"""
    result = subprocess.run(["diskutil", "eject", volume_path], capture_output=True, text=True)
    if result.returncode == 0:
        return f"Expulsado correctamente: {volume_path}"
    return f"Error al expulsar: {result.stderr}"


if __name__ == "__main__":
    mcp.run()
