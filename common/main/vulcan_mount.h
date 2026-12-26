// Shared by the camera and Vulcan firing path. Local +Z points down the bore.
namespace dsx {
struct vulcan_mount {
    vms_matrix basis;
    vms_vector pivot,eye;
    explicit vulcan_mount(const object &ship,bool aiming):
        basis(aiming?vm_matrix_x_matrix(ship.orient,vm_angles_2_matrix(vms_angvec{
            static_cast<fixang>(pyro::gun_pitch),0,static_cast<fixang>(pyro::gun_yaw)})):ship.orient),
        pivot(vm_vec_scale_add(ship.pos,ship.orient.uvec,-fl2f(1.95f))),
        eye(vm_vec_scale_add(pivot,basis.uvec,-fl2f(.88f)))
    {
        if(!aiming)return;
        vm_vec_scale_add2(eye,basis.fvec,fl2f(.20f));
        // Never allow the sight to cross a closed door or the floor.
        fvi_info hit;
        const auto result=find_vector_intersection(fvi_query{ship.pos,eye,
            fvi_query::unused_ignore_obj_list,fvi_query::unused_LevelUniqueObjectState,
            fvi_query::unused_Robot_info,0,object_none},ship.segnum,F1_0/6,hit);
        if(result==fvi_hit_type::Wall)eye=vm_vec_scale_add(hit.hit_pnt,hit.hit_wallnorm,F1_0/8);
        else if(result!=fvi_hit_type::None)eye=ship.pos;
    }
};
}
