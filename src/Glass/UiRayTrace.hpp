#pragma once

namespace spatialui::glass::detail {
// Hardware traversal for analytic tensor primitives. The solver writes the
// AABBs in stable tensor-index order, avoiding a CPU readback or triangulation.
class UiRayTrace {
 struct Storage {
  VkDevice device{};
  VkBuffer buffer{};
  VkDeviceMemory memory{};
  ~Storage(){if(buffer)vkDestroyBuffer(device,buffer,nullptr);if(memory)vkFreeMemory(device,memory,nullptr);}
 };
 struct Acceleration {
  Storage storage;
  VkDevice device{};
  PFN_vkDestroyAccelerationStructureKHR destroy{};
  VkAccelerationStructureKHR handle{};
  VkAccelerationStructureGeometryKHR geometry{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR};
  VkAccelerationStructureBuildGeometryInfoKHR build{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR};
  VkAccelerationStructureBuildRangeInfoKHR range{};
  ~Acceleration(){if(handle)destroy(device,handle,nullptr);}
 };
 VkDevice device_;
 VkPhysicalDevice gpu_;
 PFN_vkCreateAccelerationStructureKHR create_;
 PFN_vkDestroyAccelerationStructureKHR destroy_;
 PFN_vkGetAccelerationStructureDeviceAddressKHR asAddress_;
 PFN_vkGetAccelerationStructureBuildSizesKHR sizes_;
 PFN_vkCmdBuildAccelerationStructuresKHR build_;
 PFN_vkGetBufferDeviceAddress bufferAddress_;
 Storage instances_,scratch_;
 Acceleration bottom_,top_;
 template<class Fn> Fn proc(const char* name) {
  auto f=reinterpret_cast<Fn>(vkGetDeviceProcAddr(device_,name));
  if(!f)throw std::runtime_error(std::string("Missing Vulkan UI ray command: ")+name);
  return f;
 }
 static void check(VkResult result,const char* where){
  if(result!=VK_SUCCESS)throw std::runtime_error(std::string(where)+": Vulkan "+std::to_string(result));
 }
 void allocate(Storage& s,VkDeviceSize size,VkBufferUsageFlags usage,VkMemoryPropertyFlags flags){
  s.device=device_;
  VkBufferCreateInfo b{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
  b.size=size;b.usage=usage|VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
  check(vkCreateBuffer(device_,&b,nullptr,&s.buffer),"Create UI ray buffer");
  VkMemoryRequirements req{};vkGetBufferMemoryRequirements(device_,s.buffer,&req);
  VkPhysicalDeviceMemoryProperties props{};vkGetPhysicalDeviceMemoryProperties(gpu_,&props);
  uint32_t type=0;
  for(;type<props.memoryTypeCount;++type)
   if((req.memoryTypeBits&(1u<<type))&&(props.memoryTypes[type].propertyFlags&flags)==flags)break;
  if(type==props.memoryTypeCount)throw std::runtime_error("No UI ray buffer memory type");
  VkMemoryAllocateFlagsInfo f{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO};
  f.flags=VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
  VkMemoryAllocateInfo a{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
  a.pNext=&f;a.allocationSize=req.size;a.memoryTypeIndex=type;
  check(vkAllocateMemory(device_,&a,nullptr,&s.memory),"Allocate UI ray buffer");
  check(vkBindBufferMemory(device_,s.buffer,s.memory,0),"Bind UI ray buffer");
 }
 VkDeviceAddress address(VkBuffer buffer)const{
  VkBufferDeviceAddressInfo b{VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO};b.buffer=buffer;
  return bufferAddress_(device_,&b);
 }
 VkDeviceSize prepare(Acceleration& a,VkAccelerationStructureTypeKHR type,uint32_t count){
  a.device=device_;a.destroy=destroy_;
  a.build.type=type;a.build.geometryCount=1;a.build.pGeometries=&a.geometry;
  a.build.flags=VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_BUILD_BIT_KHR;
  a.range.primitiveCount=count;
  VkAccelerationStructureBuildSizesInfoKHR sizes{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR};
  sizes_(device_,VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR,&a.build,&count,&sizes);
  allocate(a.storage,sizes.accelerationStructureSize,VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
  VkAccelerationStructureCreateInfoKHR c{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR};
  c.type=type;c.buffer=a.storage.buffer;c.size=sizes.accelerationStructureSize;
  check(create_(device_,&c,nullptr,&a.handle),"Create UI ray acceleration structure");
  a.build.dstAccelerationStructure=a.handle;
  return sizes.buildScratchSize;
 }
 public:
 UiRayTrace(VkDevice device,VkPhysicalDevice gpu,VkBuffer solved,VkDeviceSize offset,uint32_t capacity)
  :device_(device),gpu_(gpu),
   create_(proc<PFN_vkCreateAccelerationStructureKHR>("vkCreateAccelerationStructureKHR")),
   destroy_(proc<PFN_vkDestroyAccelerationStructureKHR>("vkDestroyAccelerationStructureKHR")),
   asAddress_(proc<PFN_vkGetAccelerationStructureDeviceAddressKHR>("vkGetAccelerationStructureDeviceAddressKHR")),
   sizes_(proc<PFN_vkGetAccelerationStructureBuildSizesKHR>("vkGetAccelerationStructureBuildSizesKHR")),
   build_(proc<PFN_vkCmdBuildAccelerationStructuresKHR>("vkCmdBuildAccelerationStructuresKHR")),
   bufferAddress_(proc<PFN_vkGetBufferDeviceAddress>("vkGetBufferDeviceAddress")){
  VkPhysicalDeviceAccelerationStructurePropertiesKHR p{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR};
  VkPhysicalDeviceProperties2 props{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};props.pNext=&p;
  vkGetPhysicalDeviceProperties2(gpu,&props);
  if(capacity>p.maxPrimitiveCount||p.maxInstanceCount<1||p.maxPerStageDescriptorAccelerationStructures<1)
   throw std::runtime_error("GPU cannot hold Tensor UI ray geometry");
  constexpr auto input=VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR;
  static_assert(sizeof(VkAabbPositionsKHR)==24);
  VkAccelerationStructureGeometryAabbsDataKHR aabb{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_AABBS_DATA_KHR};
  aabb.data.deviceAddress=address(solved)+offset;aabb.stride=sizeof(VkAabbPositionsKHR);
  if(aabb.data.deviceAddress%8)throw std::runtime_error("UI ray boxes are misaligned");
  bottom_.geometry.geometryType=VK_GEOMETRY_TYPE_AABBS_KHR;bottom_.geometry.geometry.aabbs=aabb;
  const auto bottomScratch=prepare(bottom_,VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR,capacity);
  allocate(instances_,sizeof(VkAccelerationStructureInstanceKHR),input,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
  VkAccelerationStructureDeviceAddressInfoKHR a{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR};
  a.accelerationStructure=bottom_.handle;
  VkAccelerationStructureInstanceKHR i{};
  i.transform.matrix[0][0]=i.transform.matrix[1][1]=i.transform.matrix[2][2]=1.f;
  i.mask=0xff;i.accelerationStructureReference=asAddress_(device_,&a);
  void* mapped=nullptr;
  check(vkMapMemory(device_,instances_.memory,0,sizeof(i),0,&mapped),"Map UI ray instance");
  std::memcpy(mapped,&i,sizeof(i));vkUnmapMemory(device_,instances_.memory);
  top_.geometry.geometryType=VK_GEOMETRY_TYPE_INSTANCES_KHR;
  VkAccelerationStructureGeometryInstancesDataKHR instanceData{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR};
  instanceData.data.deviceAddress=address(instances_.buffer);top_.geometry.geometry.instances=instanceData;
  const auto topScratch=prepare(top_,VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR,1);
  const VkDeviceSize align=p.minAccelerationStructureScratchOffsetAlignment;
  allocate(scratch_,std::max(topScratch,bottomScratch)+align,VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
  top_.build.scratchData.deviceAddress=bottom_.build.scratchData.deviceAddress=(address(scratch_.buffer)+align-1)&~(align-1);
 }
 VkAccelerationStructureKHR handle()const{return top_.handle;}
 void record(VkCommandBuffer cmd){
  constexpr auto as=VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR;
  VkMemoryBarrier m{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
  m.srcAccessMask=VK_ACCESS_SHADER_WRITE_BIT|VK_ACCESS_HOST_WRITE_BIT;
  m.dstAccessMask=VK_ACCESS_SHADER_READ_BIT|VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR;
  vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT|VK_PIPELINE_STAGE_HOST_BIT,as,0,1,&m,0,nullptr,0,nullptr);
  const auto* bottom=&bottom_.range;
  build_(cmd,1,&bottom_.build,&bottom);
  m.srcAccessMask=VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR;
  m.dstAccessMask=VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR|VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR;
  vkCmdPipelineBarrier(cmd,as,as,0,1,&m,0,nullptr,0,nullptr);
  const auto* top=&top_.range;
  build_(cmd,1,&top_.build,&top);
  m.dstAccessMask=VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR;
  vkCmdPipelineBarrier(cmd,as,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,0,1,&m,0,nullptr,0,nullptr);
 }
};
}
