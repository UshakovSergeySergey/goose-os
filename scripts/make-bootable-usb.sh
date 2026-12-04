#!/usr/bin/env bash

set -euo pipefail

print_usage() {
  cat <<EOF
Usage: sudo $(basename "$0") /path/to/goose-os.iso /dev/sdX

Writes a bootable GooseOS hybrid ISO image to the specified block device.

Arguments:
  goose-os.iso  Path to the GooseOS ISO image (e.g., build/goose-os.iso)
  /dev/sdX      Target block device (entire disk, NOT a partition), e.g., /dev/sdb

Notes:
  - This will ERASE ALL DATA on the target device.
  - The script will unmount any mounted partitions on the target device.
  - Both UEFI and Legacy BIOS boot are supported by the hybrid Limine ISO.
EOF
}

log_info() { echo "[INFO] $*"; }
log_warn() { echo "[WARN] $*" 1>&2; }
log_error() { echo "[ERROR] $*" 1>&2; }

require_root() {
  if [[ "${EUID:-$(id -u)}" -ne 0 ]]; then
    log_error "This script must be run as root. Use sudo."
    exit 1
  fi
}

validate_args() {
  if [[ $# -ne 2 ]]; then
    print_usage
    exit 1
  fi

  ISO_PATH="$1"
  TARGET_DEVICE="$2"

  if [[ ! -f "${ISO_PATH}" ]]; then
    log_error "ISO image not found: ${ISO_PATH}"
    exit 1
  fi

  if [[ ! -b "${TARGET_DEVICE}" ]]; then
    log_error "Target device is not a block device: ${TARGET_DEVICE}"
    exit 1
  fi

  # Disallow partitions like /dev/sdb1, require whole-disk like /dev/sdb
  local dev_type
  dev_type=$(lsblk -no TYPE "${TARGET_DEVICE}" | head -n1 || true)
  if [[ "${dev_type}" != "disk" ]]; then
    log_error "Target must be a whole-disk device (TYPE=disk), got TYPE=${dev_type} for ${TARGET_DEVICE}"
    exit 1
  fi
}

show_device_overview() {
  log_info "Target device overview (lsblk):"
  lsblk -o NAME,MODEL,SIZE,RM,RO,TYPE,TRAN,MOUNTPOINT "${TARGET_DEVICE}" || true

  local rm_flag tran bus
  rm_flag=$(lsblk -no RM "${TARGET_DEVICE}" | head -n1 || echo "")
  tran=$(lsblk -no TRAN "${TARGET_DEVICE}" | head -n1 || echo "")
  bus="${tran:-unknown}"

  if [[ "${rm_flag}" == "0" ]]; then
    log_warn "Device reports RM=0 (non-removable). Ensure this is indeed a USB drive and not a system disk."
  fi
  log_info "Detected bus: ${bus}"
}

confirm_destruction() {
  echo
  echo "About to WRITE image: ${ISO_PATH}"
  echo "             TO disk: ${TARGET_DEVICE}"
  echo "ALL DATA on ${TARGET_DEVICE} WILL BE LOST."
  echo -n "Type YES to proceed: "
  read -r answer
  if [[ "${answer}" != "YES" ]]; then
    log_error "Aborted by user."
    exit 1
  fi
}

unmount_partitions() {
  log_info "Unmounting any mounted partitions on ${TARGET_DEVICE} ..."
  while IFS= read -r line; do
    local part mountpoint
    part=$(awk '{print $1}' <<<"${line}")
    mountpoint=$(awk '{print $2}' <<<"${line}")
    if [[ -n "${mountpoint}" && "${mountpoint}" != "-" ]]; then
      log_info "umount ${mountpoint} (partition /dev/${part})"
      umount -f "${mountpoint}" || true
    fi
  done < <(lsblk -ln -o NAME,MOUNTPOINT "${TARGET_DEVICE}" | tail -n +2)
}

wipe_signatures() {
  if command -v wipefs >/dev/null 2>&1; then
    log_info "Wiping filesystem signatures on ${TARGET_DEVICE} ..."
    wipefs -a "${TARGET_DEVICE}" || true
  else
    log_warn "wipefs not found; skipping signature wipe."
  fi
}

write_image() {
  log_info "Writing GooseOS image to ${TARGET_DEVICE} ..."
  if command -v pv >/dev/null 2>&1; then
    pv "${ISO_PATH}" | dd of="${TARGET_DEVICE}" bs=4M iflag=fullblock oflag=direct conv=fsync status=none
  else
    dd if="${ISO_PATH}" of="${TARGET_DEVICE}" bs=4M iflag=fullblock oflag=direct conv=fsync status=progress
  fi
  sync
  log_info "Image write completed. Refreshing partition table ..."
  if command -v partprobe >/dev/null 2>&1; then
    partprobe "${TARGET_DEVICE}" || true
  fi
}

post_note() {
  echo
  log_info "Done. You can safely unplug the USB drive and boot GooseOS on real hardware."
}

main() {
  require_root
  validate_args "$@"
  show_device_overview
  confirm_destruction
  unmount_partitions
  wipe_signatures
  write_image
  post_note
}

main "$@"
