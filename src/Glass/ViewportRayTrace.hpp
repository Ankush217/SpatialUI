#pragma once

// Internal Vulkan ray-query acceleration for viewport geometry. Kept separate
// from the baseline pipeline so Vulkan 1.1 and non-RT devices remain supported.
namespace spatialui::glass::detail {
class ViewportRayTrace {
 struct Memory {
  VkDevice dev{};
  VkBuffer buffer{};
  VkDeviceMemory memory{};
  void* mapped{};
  Memory()=default;
  Memory(const Memory&)=delete;
  Memory& operator=(const Memory&)=delete;
  ~Memory(){if(mapped)vkUnmapMemory(dev,memory);if(buffer)vkDestroyBuffer(dev,buffer,nullptr);if(memory)vkFreeMemory(dev,memory,nullptr);}
 };
 struct Structure {
  Memory memory;
  VkDevice dev{};
  PFN_vkDestroyAccelerationStructureKHR destroy{};
  VkAccelerationStructureKHR handle{};
  VkAccelerationStructureGeometryKHR geometry{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR};
  VkAccelerationStructureBuildGeometryInfoKHR info{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR};
  VkAccelerationStructureBuildRangeInfoKHR range{};
  ~Structure(){if(handle)destroy(dev,handle,nullptr);}
 };
 VkDevice dev_;
 VkPhysicalDevice gpu_;
 PFN_vkCreateAccelerationStructureKHR create_;
 PFN_vkDestroyAccelerationStructureKHR destroy_;
 PFN_vkGetAccelerationStructureDeviceAddressKHR address_;
 PFN_vkGetAccelerationStructureBuildSizesKHR sizes_;
 PFN_vkCmdBuildAccelerationStructuresKHR build_;
 PFN_vkGetBufferDeviceAddress getBufferAddress_;
 VkDeviceSize scratchAlign_{};
 std::array<Structure,4> blas_;
 Structure tlas_;
 Memory vertices_,instances_,scratch_;
 unsigned slots_{};
 static constexpr unsigned header=64,vertex=18,triangle=55;
 std::array<size_t,4> starts_{},counts_{},offsets_{};
 unsigned pending_{};
 bool initial_=true;
 template<class F> F proc(const char* name){
  auto p=reinterpret_cast<F>(vkGetDeviceProcAddr(dev_,name));
  if(!p)throw std::runtime_error(std::string("Missing Vulkan ray-query command ")+name);
  return p;
 }
 static void checked(VkResult r,const char* message){
  if(r!=VK_SUCCESS)throw std::runtime_error(std::string(message)+" (Vulkan "+std::to_string(r)+")");
 }
 void memory(Memory& b,VkDeviceSize bytes,VkBufferUsageFlags usage,bool host=false){
  b.dev=dev_;VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};bi.size=bytes;
  bi.usage=usage|VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
  checked(vkCreateBuffer(dev_,&bi,nullptr,&b.buffer),"Create ray-query buffer");
  VkMemoryRequirements req{};vkGetBufferMemoryRequirements(dev_,b.buffer,&req);
  VkPhysicalDeviceMemoryProperties props{};vkGetPhysicalDeviceMemoryProperties(gpu_,&props);
  const auto flags=host?VK_MEMORY_PROPERTY_HOST_COHERENT_BIT|VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT:VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
  uint32_t type=0;
  for(;type<props.memoryTypeCount;++type)
   if((req.memoryTypeBits&(1u<<type))&&(props.memoryTypes[type].propertyFlags&flags)==unsigned(flags))break;
  if(type==props.memoryTypeCount)throw std::runtime_error("No Vulkan ray-query memory type");
  VkMemoryAllocateFlagsInfo mf{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO};mf.flags=VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
  VkMemoryAllocateInfo alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};alloc.pNext=&mf;alloc.allocationSize=req.size;alloc.memoryTypeIndex=type;
  checked(vkAllocateMemory(dev_,&alloc,nullptr,&b.memory),"Allocate ray-query buffer");
  checked(vkBindBufferMemory(dev_,b.buffer,b.memory,0),"Bind ray-query buffer");
  if(host)checked(vkMapMemory(dev_,b.memory,0,VK_WHOLE_SIZE,0,&b.mapped),"Map ray-query buffer");
 }
 VkDeviceAddress addr(const Memory& b) const{
  VkBufferDeviceAddressInfo d{VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO};d.buffer=b.buffer;
  return getBufferAddress_(dev_,&d);
 }
 VkDeviceSize prepare(Structure& a,VkAccelerationStructureTypeKHR type,unsigned count){
  a.dev=dev_;a.destroy=destroy_;a.info.type=type;a.info.geometryCount=1;a.info.pGeometries=&a.geometry;
  a.info.flags=VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR|VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR;
  a.range.primitiveCount=count;
  VkAccelerationStructureBuildSizesInfoKHR size{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR};
  sizes_(dev_,VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR,&a.info,&count,&size);
  memory(a.memory,size.accelerationStructureSize,VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR);
  VkAccelerationStructureCreateInfoKHR c{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR};
  c.type=type;c.buffer=a.memory.buffer;c.size=size.accelerationStructureSize;
  checked(create_(dev_,&c,nullptr,&a.handle),"Create ray-query acceleration structure");
  a.info.dstAccelerationStructure=a.handle;
  return std::max(size.buildScratchSize,size.updateScratchSize);
 }
public:
 ViewportRayTrace(VkDevice dev,VkPhysicalDevice gpu,std::span<const uint32_t> words,unsigned slots)
  :dev_(dev),gpu_(gpu),
   create_(proc<PFN_vkCreateAccelerationStructureKHR>("vkCreateAccelerationStructureKHR")),
   destroy_(proc<PFN_vkDestroyAccelerationStructureKHR>("vkDestroyAccelerationStructureKHR")),
   address_(proc<PFN_vkGetAccelerationStructureDeviceAddressKHR>("vkGetAccelerationStructureDeviceAddressKHR")),
   sizes_(proc<PFN_vkGetAccelerationStructureBuildSizesKHR>("vkGetAccelerationStructureBuildSizesKHR")),
   build_(proc<PFN_vkCmdBuildAccelerationStructuresKHR>("vkCmdBuildAccelerationStructuresKHR")),
   getBufferAddress_(proc<PFN_vkGetBufferDeviceAddress>("vkGetBufferDeviceAddress")),slots_(slots),pending_((1u<<slots)-1u) {
  constexpr VkBufferUsageFlags input=VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR;
  size_t total=0;
  for(unsigned s=0;s<slots;++s){
   const auto first=words[s*header+21],last=words[s*header+22];
   if(last>words.size()||first>=last||(last-first)%triangle)throw std::runtime_error("Invalid ray-query triangle range");
   starts_[s]=first;counts_[s]=(last-first)/triangle;offsets_[s]=total*9;total+=counts_[s];
  }
  VkPhysicalDeviceAccelerationStructurePropertiesKHR p{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR};
  VkPhysicalDeviceProperties2 p2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};p2.pNext=&p;
  vkGetPhysicalDeviceProperties2(gpu_,&p2);scratchAlign_=p.minAccelerationStructureScratchOffsetAlignment;
  if(slots>p.maxInstanceCount||std::any_of(counts_.begin(),counts_.end(),[&](size_t n){return n>p.maxPrimitiveCount;}))
   throw std::runtime_error("Viewport exceeds Vulkan ray-query geometry limits");
  memory(vertices_,total*9*sizeof(uint32_t),input,true);
  memory(instances_,slots*sizeof(VkAccelerationStructureInstanceKHR),input,true);
  std::array<VkDeviceSize,5> scratchSizes{};
  auto* instances=static_cast<VkAccelerationStructureInstanceKHR*>(instances_.mapped);
  refresh(words,pending_);
  for(unsigned s=0;s<slots;++s){
   auto& b=blas_[s];b.geometry.geometryType=VK_GEOMETRY_TYPE_TRIANGLES_KHR;
   VkAccelerationStructureGeometryTrianglesDataKHR tris{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR};
   tris.vertexFormat=VK_FORMAT_R32G32B32_SFLOAT;tris.vertexData.deviceAddress=addr(vertices_)+offsets_[s]*sizeof(uint32_t);
   tris.vertexStride=3*sizeof(uint32_t);tris.maxVertex=uint32_t(counts_[s]*3-1);tris.indexType=VK_INDEX_TYPE_NONE_KHR;
   b.geometry.geometry.triangles=tris;
   scratchSizes[s]=prepare(b,VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR,uint32_t(counts_[s]));
   auto& instance=instances[s];instance={};instance.mask=1u<<s;
   instance.transform.matrix[0][0]=instance.transform.matrix[1][1]=instance.transform.matrix[2][2]=1.f;
   VkAccelerationStructureDeviceAddressInfoKHR info{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR};
   info.accelerationStructure=b.handle;instance.accelerationStructureReference=address_(dev_,&info);
  }
  tlas_.geometry.geometryType=VK_GEOMETRY_TYPE_INSTANCES_KHR;
  VkAccelerationStructureGeometryInstancesDataKHR instanceInput{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR};
  instanceInput.data.deviceAddress=addr(instances_);tlas_.geometry.geometry.instances=instanceInput;
  scratchSizes[4]=prepare(tlas_,VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR,slots);
  const auto largest=*std::max_element(scratchSizes.begin(),scratchSizes.end());
  memory(scratch_,largest+scratchAlign_,VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
  const auto raw=addr(scratch_),aligned=(raw+scratchAlign_-1)&~(scratchAlign_-1);
  for(unsigned i=0;i<slots;++i)blas_[i].info.scratchData.deviceAddress=aligned;
  tlas_.info.scratchData.deviceAddress=aligned;
 }
 VkAccelerationStructureKHR handle()const{return tlas_.handle;}
 // Called only after the previous frame fence; retains allocations and TLAS
 // instance addresses when an animation changes vertex positions in one slot.
 void refresh(std::span<const uint32_t> words,unsigned mask){
  for(unsigned s=0;s<slots_;++s)if(mask&(1u<<s)){
   auto* positions=static_cast<uint32_t*>(vertices_.mapped)+offsets_[s];
   for(size_t t=0;t<counts_[s];++t)for(unsigned v=0;v<3;++v){
    std::memcpy(positions,words.data()+starts_[s]+t*triangle+v*vertex,3*sizeof(uint32_t));positions+=3;
   }
  }
  pending_|=mask;
 }
 void record(VkCommandBuffer cmd){
  if(!pending_)return;
  constexpr auto stage=VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR;
  VkMemoryBarrier m{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
  m.srcAccessMask=VK_ACCESS_HOST_WRITE_BIT;m.dstAccessMask=VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR|VK_ACCESS_SHADER_READ_BIT;
  vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_HOST_BIT,stage,0,1,&m,0,nullptr,0,nullptr);
  m.srcAccessMask=VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR;
  m.dstAccessMask=VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR|VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR;
  auto recordOne=[&](Structure& a){
   if(!initial_){
    a.info.mode=VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR;
    a.info.srcAccelerationStructure=a.handle;
   }
   const auto* range=&a.range;build_(cmd,1,&a.info,&range);
  };
  for(unsigned i=0;i<slots_;++i)if(pending_&(1u<<i)){
   recordOne(blas_[i]);
   vkCmdPipelineBarrier(cmd,stage,stage,0,1,&m,0,nullptr,0,nullptr);
  }
  recordOne(tlas_);
  m.dstAccessMask=VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR;
  vkCmdPipelineBarrier(cmd,stage,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,0,1,&m,0,nullptr,0,nullptr);
  initial_=false;pending_=0;
 }
};
}
