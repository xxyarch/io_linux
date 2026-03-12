# make clean && make

KERNEL_VERSION=$(uname -r)
DIR_I=/lib/modules/${KERNEL_VERSION}/pcie3x
modules_file=/etc/modules-load.d/modules.conf
dri_name=pcie3x_dri
grep_num=$(grep "${dri_name}" ${modules_file} -c)

echo "DIR_I=${DIR_I}"
echo "modules_file=${modules_file}"
echo "dri_name=${dri_name}"
echo "grep_num=${grep_num}"

if [ -f ${modules_file} ]; then
	echo "${modules_file} is exist!"
else
	echo "${modules_file} is not exist!"
	touch ${modules_file}
	if [ -f ${modules_file} ]; then
		echo "${modules_file} create succeed!"
	else
		echo "${modules_file} create failed! exit 0"
		exit 0
	fi
fi

if [ ${grep_num} -eq 0 ]; then
	echo "modify ${modules_file}!"
	echo "${dri_name}" >> ${modules_file}
else
	echo "${dri_name} is already in ${modules_file}! just cover file!"
fi
echo "cover file ..."
mkdir ${DIR_I} -p && cp ./${dri_name}.ko ${DIR_I} -f && depmod &&
echo "ok"
